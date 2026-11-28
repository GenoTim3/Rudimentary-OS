#include "user.h"

// tuning knobs (set properly in checkpoint 3)
#define B_ROUNDS  3
#define B_ITERS   2000000
#define B_N       64

static u32 work(u32 *d, u32 n, u32 iters) {
    u32 h = 2166136261u;
    for (u32 k = 0; k < iters; k += 1) {
        u32 i = k % n;
        h ^= d[i] & 0xFF;
        h *= 16777619u;
        d[i] += h;
    }
    return h;
}

PROG_ENTRY void prog_main(void) {
    u32 data[B_N];
    for (u32 i = 0; i < B_N; i += 1)
        data[i] = i * 40503u + 7;

    for (u32 r = 1; r <= B_ROUNDS; r += 1) {
        u32 h = work(data, B_N, B_ITERS);
        usys_puts("[B] round ");
        usys_put_u32(r);
        usys_puts(" hash ");
        usys_put_u32(h);
        usys_puts("\n");
    }
    usys_exit();
}