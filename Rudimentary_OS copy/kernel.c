#include "kernel.h"
#include "sbi.h"
#include "strings.h"
#include "shell.h"
#include "O5.h"
#include "proc.h"

usize kernel_id_hart = 0;
usize kernel_ptr_dtb = 0;

void interrupts_enable();
void interrupts_timer_enable();
u64 timer_get();

// QEMU virt: the time CSR ticks at 10 MHz, so 100 ms = 1,000,000 ticks
#define TIMER_HZ       10000000u
#define TIMER_QUANTUM  1000000ULL

static u32 kernel_boot_ticks = 0;
u64 kernel_timeout_n = 0;


void kernel_msg(char *str_nt) {
    isize len = chars_len(str_nt);
    sbi_debug_console_write(len, (u32) str_nt, 0);
}

void kernel_msg_bstr(BStr *bstr) {
    sbi_debug_console_write(bstr->len, (u32) bstr->bytes, 0);
}

static void kernel_msg_u32(u32 v, usize fmt) {
    char cbuf[32];
    u32_to_chars_fmt(v, cbuf, 32, fmt);
    kernel_msg(cbuf);
}


void kernel_init_msg() {
    kernel_msg("\n");
    kernel_msg(O5_NAME " '" O5_EDITION "'");
    kernel_msg(" (" O5_VERSION ")\n");
    kernel_msg("\n");

    const isize cbuf_len = 256;
    char cbuf[cbuf_len];
    kernel_msg("  id_hart = ");
    i32_to_chars(kernel_id_hart, cbuf, cbuf_len);
    kernel_msg(cbuf);
    kernel_msg("\n");

    kernel_msg("  ptr_dtb = ");
    u32_to_chars_fmt(kernel_ptr_dtb, cbuf, cbuf_len, FMT_SHOW_HEX | FMT_SHOW_SEP4 | FMT_SHOW_SIGN );
    kernel_msg(cbuf);
    kernel_msg("\n");
    kernel_msg("\n");
}


void kernel_init_interrupts() {
    kernel_msg("enable timer interrupts (100 ms)\n");
    interrupts_enable();                    // stvec -> trap_entry
    kernel_boot_ticks = (u32) timer_get();
    sbi_set_timer(timer_get() + TIMER_QUANTUM);
    interrupts_timer_enable();              // sie.STIE; only taken once we are in U-mode
}


void kernel_init() {
    kernel_init_msg();
    kernel_init_interrupts();

    proc_init();
    proc_run_first();

    // no-return
}


// called from the trap handler on every timer interrupt: arm the next slice
void kernel_timeout() {
    kernel_timeout_n += 1;
    sbi_set_timer(timer_get() + TIMER_QUANTUM);   // also clears the pending STIP
}


// all processes finished -> report and power off
void kernel_all_done() {
    u32 tenths = ((u32) timer_get() - kernel_boot_ticks) / (TIMER_HZ / 10);
    kernel_msg("[kernel] all processes finished, run time ");
    kernel_msg_u32(tenths / 10, FMT_DEC);
    kernel_msg(".");
    kernel_msg_u32(tenths % 10, FMT_DEC);
    kernel_msg(" s, ");
    kernel_msg_u32((u32) kernel_timeout_n, FMT_DEC);
    kernel_msg(" timer interrupts\n");
    kernel_msg("[kernel] SHUTDOWN\n");
    sbi_system_reset(SBI_SRST_TYPE_SHUTDOWN, SBI_SRST_REASON_NONE);
    for (;;) { }
}


o5ret_t kernel_scall_read(u32 port, u32 num_bytes, u8 *ptr_bytes) {
    sbiret_t sbiret = sbi_debug_console_read(num_bytes, (u32) ptr_bytes, 0);
    o5ret_t ret = { .status = sbiret.error, .value = sbiret.value };
    return ret;
}

o5ret_t kernel_scall_write(u32 port, u32 num_bytes, u8 *ptr_bytes) {
    sbiret_t sbiret = sbi_debug_console_write(num_bytes, (u32) ptr_bytes, 0);
    o5ret_t ret = { .status = sbiret.error, .value = sbiret.value };
    return ret;
}

o5ret_t kernel_scall_info() {
    kernel_msg("[kernel:scall_info]\n");
    kernel_msg("  Note: We are in S-mode now.\n");
    kernel_msg("  \n");
    o5ret_t ret = { .status = O5_SUCCESS, .value = 0 };
    return ret;
}

void kernel_scall_fini() {
    kernel_msg("[kernel:scall_fini] SHUTDOWN\n");
    sbi_system_reset(SBI_SRST_TYPE_SHUTDOWN, SBI_SRST_REASON_NONE);
    // no-return
}


// ---- trap handling -------------------------------------------------------

static inline u32 csr_scause(void) { u32 v; __asm__ volatile("csrr %0, scause" : "=r"(v)); return v; }
static inline u32 csr_stval(void)  { u32 v; __asm__ volatile("csrr %0, stval"  : "=r"(v)); return v; }
static inline u32 csr_sepc(void)   { u32 v; __asm__ volatile("csrr %0, sepc"   : "=r"(v)); return v; }
static inline void csr_write_sepc(u32 v) { __asm__ volatile("csrw sepc, %0" : : "r"(v)); }

#define SCAUSE_INTERRUPT  0x80000000u
#define SCAUSE_S_TIMER    5u
#define SCAUSE_U_ECALL    8u

static void set_ret(proc_t *p, isize status, isize value) {
    p->regs[10] = (u32) status;     // a0
    p->regs[11] = (u32) value;      // a1
}

// ABI: a7 = O5_MAGIC | call number, a0..a2 = arguments, result in a0 (status) / a1 (value)
static void kernel_syscall(proc_t *p) {
    u32 a0 = p->regs[10];
    u32 a1 = p->regs[11];
    u32 a2 = p->regs[12];
    u32 a7 = p->regs[17];

    if ((a7 & O5_MAGIC_MASK) != O5_MAGIC) {
        set_ret(p, O5_ERR_INVALID, 0);
        return;
    }

    switch (a7 & O5_NUM_MASK) {
    case O5_CALL_PID:
        set_ret(p, O5_SUCCESS, p->pid);
        break;
    case O5_CALL_YIELD:
        set_ret(p, O5_SUCCESS, 0);
        proc_schedule();
        break;
    case O5_CALL_EXIT:
        proc_exit(p);
        break;
    case O5_CALL_WRITE:
        if (!proc_owns_range(p, a2, a1)) {
            set_ret(p, O5_ERR_FAULT, 0);
        } else {
            o5ret_t r = kernel_scall_write(a0, a1, (u8 *) a2);
            set_ret(p, r.status, r.value);
        }
        break;
    case O5_CALL_INFO: {
        o5ret_t r = kernel_scall_info();
        set_ret(p, r.status, r.value);
        break;
    }
    case O5_CALL_FINI:
        kernel_scall_fini();
        break;
    default:
        set_ret(p, O5_ERR_INVALID, 0);
        break;
    }
}

// Called from trap_entry (switch.s) with a pointer to the saved register frame.
// Whatever process is proc_current when this returns is the one that resumes.
void trap_handler(u32 *frame) {
    proc_t *p = proc_current;
    u32 cause = csr_scause();

    // save the interrupted process
    for (u32 i = 1; i < 32; i += 1)
        p->regs[i] = frame[i];
    p->sepc = csr_sepc();

    if (cause & SCAUSE_INTERRUPT) {
        if ((cause & ~SCAUSE_INTERRUPT) == SCAUSE_S_TIMER) {
            kernel_timeout();
            proc_schedule();                // preempt: round robin
        } else {
            kernel_msg("[kernel] unexpected interrupt\n");
        }
    } else if (cause == SCAUSE_U_ECALL) {
        p->sepc += 4;                       // resume after the ecall
        kernel_syscall(p);
    } else {
        // fault in user code: report and kill that process only
        kernel_msg("[kernel] pid ");
        kernel_msg_u32(p->pid, FMT_DEC);
        kernel_msg(" fault, scause ");
        kernel_msg_u32(cause, FMT_SHOW_HEX);
        kernel_msg(" sepc ");
        kernel_msg_u32(p->sepc, FMT_SHOW_HEX);
        kernel_msg(" stval ");
        kernel_msg_u32(csr_stval(), FMT_SHOW_HEX);
        kernel_msg("\n");
        proc_exit(p);
    }

    // load the process that runs next
    proc_t *n = proc_current;
    for (u32 i = 1; i < 32; i += 1)
        frame[i] = n->regs[i];
    csr_write_sepc(n->sepc);
}