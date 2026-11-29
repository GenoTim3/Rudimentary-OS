#include "user.h"

// tuning knobs: 3 x A and 2 x B share one CPU, so total run time ~ 5 x (rounds x time per round).
// Run once, read the run time the kernel prints at shutdown, scale ITERS to land at ~45 s.
#define A_ROUNDS  10
#define A_ITERS   160000000u     // loop iterations per round
#define A_N       64

static u32 work(u32 *d, u32 n, u32 iters) {
    u32 acc = 0;
    for (u32 k = 0; k < iters; k += 1) {
        u32 i = k % n;
        d[i] = d[i] * 1664525u + 1013904223u + acc;
        acc ^= d[i] >> 7;
    }
    return acc;
}

PROG_ENTRY void prog_main(void) {
    u32 data[A_N];                      // data lives on the stack
    for (u32 i = 0; i < A_N; i += 1)
        data[i] = i * 2654435761u + 1;

    for (u32 r = 1; r <= A_ROUNDS; r += 1) {
        u32 acc = work(data, A_N, A_ITERS);
        usys_report("A", r, A_ROUNDS, "acc", acc);
    }
    usys_exit();
}