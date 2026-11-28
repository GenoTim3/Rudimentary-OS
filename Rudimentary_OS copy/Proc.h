#pragma once

#include "common.h"

#define NPROC           5
#define PAGE_SIZE       0x1000
#define STACK_PAGES     4               // 16 KiB per process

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
    u32   regs[32];      // saved x0..x31 (used from checkpoint 2)
    usize sepc;          // saved user pc (used from checkpoint 2)
    usize entry;         // address of first instruction (= base)
    usize base;          // first code page
    usize code_pages;
    usize stack_base;    // lowest stack address
    usize sp;            // initial / saved user sp
} proc_t;

extern proc_t  proc_table[NPROC];
extern proc_t *proc_current;

void    proc_init(void);        // creates all NPROC processes, prints table
proc_t *proc_create(u32 prog);
void    proc_run_first(void);   // enters process 0 in U-mode, no return