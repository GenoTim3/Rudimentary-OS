#include "user.h"

// tuning knobs (set properly in checkpoint 3)
#define A_ROUNDS  3
#define A_ITERS   2000000       // loop iterations per round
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
        usys_puts("[A] round ");
        usys_put_u32(r);
        usys_puts(" acc ");
        usys_put_u32(acc);
        usys_puts("\n");
    }
    usys_exit();
}