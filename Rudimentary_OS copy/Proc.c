#include "proc.h"
#include "strings.h"

void kernel_msg(char *str_nt);                // kernel.c
void user_enter(usize entry, usize sp);       // switch.s

// flat program images, linked into the "hard drive" by kernel.ld
extern u8 _binary_prog_a_bin_start[];
extern u8 _binary_prog_a_bin_end[];
extern u8 _binary_prog_b_bin_start[];
extern u8 _binary_prog_b_bin_end[];

typedef struct {
    char *name;
    u8   *start;
    u8   *end;
} prog_t;

static prog_t progs[2] = {
    { "A", _binary_prog_a_bin_start, _binary_prog_a_bin_end },
    { "B", _binary_prog_b_bin_start, _binary_prog_b_bin_end },
};

proc_t  proc_table[NPROC];
proc_t *proc_current = 0;
static u32   proc_count = 0;
static usize pool_next = PROC_POOL_BASE;

// bump allocator for 4KiB pages from the lower 64MiB, returns zeroed memory
static usize page_alloc(usize n_pages) {
    usize addr = pool_next;
    usize size = n_pages * PAGE_SIZE;
    if (addr + size > PROC_POOL_END)
        return 0;
    pool_next += size;
    u8 *p = (u8 *) addr;
    for (usize i = 0; i < size; i += 1)
        p[i] = 0;
    return addr;
}

static void msg_num(char *label, u32 v, usize fmt) {
    char cbuf[32];
    kernel_msg(label);
    u32_to_chars_fmt(v, cbuf, 32, fmt);
    kernel_msg(cbuf);
}

proc_t *proc_create(u32 prog) {
    if (proc_count >= NPROC || prog > PROG_B)
        return 0;

    prog_t *pg = &progs[prog];
    usize size = (usize) (pg->end - pg->start);
    usize code_pages = (size + PAGE_SIZE - 1) / PAGE_SIZE;

    usize base  = page_alloc(code_pages);
    usize stack = page_alloc(STACK_PAGES);
    if (base == 0 || stack == 0)
        return 0;

    // "load from disk": copy image from upper 64MiB to lower 64MiB
    u8 *dst = (u8 *) base;
    for (usize i = 0; i < size; i += 1)
        dst[i] = pg->start[i];
    __asm__ volatile("fence.i");

    proc_t *p = &proc_table[proc_count];
    p->pid        = proc_count;
    p->state      = PROC_READY;
    p->prog       = prog;
    p->sepc       = base;
    p->entry      = base;
    p->base       = base;
    p->code_pages = code_pages;
    p->stack_base = stack;
    p->sp         = stack + STACK_PAGES * PAGE_SIZE;
    for (u32 r = 0; r < 32; r += 1)
        p->regs[r] = 0;

    proc_count += 1;
    return p;
}

static void proc_dump(void) {
    kernel_msg("processes:\n");
    for (u32 i = 0; i < proc_count; i += 1) {
        proc_t *p = &proc_table[i];
        msg_num("  pid ", p->pid, FMT_DEC);
        kernel_msg(" prog ");
        kernel_msg(progs[p->prog].name);
        msg_num(" base ", p->base, FMT_SHOW_HEX);
        msg_num(" sp ", p->sp, FMT_SHOW_HEX);
        msg_num(" pages ", p->code_pages, FMT_DEC);
        kernel_msg("\n");
    }
    kernel_msg("\n");
}

void proc_init(void) {
    u32 order[NPROC] = { PROG_A, PROG_B, PROG_A, PROG_B, PROG_A };
    for (u32 i = 0; i < NPROC; i += 1) {
        if (proc_create(order[i]) == 0) {
            kernel_msg("[kernel:proc] proc_create failed\n");
            return;
        }
    }
    proc_dump();
}

void proc_run_first(void) {
    proc_t *p = &proc_table[0];
    p->state = PROC_RUNNING;
    proc_current = p;
    kernel_msg("enter U-mode, pid 0\n");
    user_enter(p->entry, p->sp);
    // no-return
}