#pragma once

#include "common.h"

#define NPROC           5
#define PAGE_SIZE       0x1000
#define STACK_PAGES     4               // 16 KiB per process

// ISR stack (see boot.s): traps save a 128 byte frame just below this address
#define ISR_STACK_TOP     0x80400000
#define TRAP_FRAME_BYTES  128

// lower 64MiB of RAM, above kernel, ISR stack (4MB), kernel stack (8MB)
#define PROC_POOL_BASE  0x82000000
#define PROC_POOL_END   0x84000000      // start of the "hard drive"

#define PROG_A 0
#define PROG_B 1

#define PROC_UNUSED   0
#define PROC_READY    1
#define PROC_RUNNING  2
#define PROC_DONE     3

typedef struct {
    u32   pid;
    u32   state;
    u32   prog;          // PROG_A or PROG_B
    u32   regs[32];      // saved x0..x31 (regs[2] = user sp)
    usize sepc;          // saved user pc
    usize entry;         // address of first instruction (= base)
    usize base;          // first code page
    usize code_pages;
    usize stack_base;    // lowest stack address
    usize sp;            // initial user sp (top of stack)
} proc_t;

extern proc_t  proc_table[NPROC];
extern proc_t *proc_current;

void    proc_init(void);        // creates all NPROC processes, prints table
proc_t *proc_create(u32 prog);
void    proc_run_first(void);   // enters process 0 in U-mode, no return

void    proc_schedule(void);    // round robin: current -> READY, pick next READY (shuts down if none)
void    proc_exit(proc_t *p);   // mark DONE, then schedule
int     proc_owns_range(proc_t *p, usize addr, usize len);   // is [addr, addr+len) inside p's code/stack?