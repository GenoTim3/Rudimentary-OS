#pragma once
// helpers for user programs: no globals, everything inline

#include "common.h"
#include "O5.h"

// result of the call is in a0 (status) and a1 (value); we return the value
static inline isize usys_call(u32 num, u32 a0, u32 a1, u32 a2) {
    register u32 r0 __asm__("a0") = a0;
    register u32 r1 __asm__("a1") = a1;
    register u32 r2 __asm__("a2") = a2;
    register u32 r7 __asm__("a7") = num | O5_MAGIC;
    __asm__ volatile("ecall" : "+r"(r0), "+r"(r1) : "r"(r2), "r"(r7) : "memory");
    return (isize) r1;
}

// write(port, num_bytes, ptr), same argument order as o5_write()
static inline void usys_write(const char *s, u32 len) {
    usys_call(O5_CALL_WRITE, O5_IN, len, (u32) s);
}

static inline u32 usys_pid(void) {
    return (u32) usys_call(O5_CALL_PID, 0, 0, 0);
}

static inline void usys_yield(void) {
    usys_call(O5_CALL_YIELD, 0, 0, 0);
}

static inline __attribute__((noreturn)) void usys_exit(void) {
    usys_call(O5_CALL_EXIT, 0, 0, 0);
    for (;;) { }
}

// --- building one output line on the stack ---------------------------------
// A line is sent with ONE write call, so a timer interrupt cannot split it and
// interleave it with another process's output.

static inline u32 usys_cat_str(char *b, u32 n, const char *s) {
    while (*s != '\0') {
        b[n] = *s;
        n += 1;
        s += 1;
    }
    return n;
}

static inline u32 usys_cat_u32(char *b, u32 n, u32 v) {
    char t[10];
    u32 k = 0;
    do {
        t[k] = (char) ('0' + v % 10);
        k += 1;
        v /= 10;
    } while (v != 0);
    while (k > 0) {
        k -= 1;
        b[n] = t[k];
        n += 1;
    }
    return n;
}

// "[A] pid 2 round 3/10 acc 123456\n"
static inline void usys_report(const char *tag, u32 round, u32 rounds,
                               const char *label, u32 value) {
    char b[96];
    u32 n = 0;
    n = usys_cat_str(b, n, "[");
    n = usys_cat_str(b, n, tag);
    n = usys_cat_str(b, n, "] pid ");
    n = usys_cat_u32(b, n, usys_pid());
    n = usys_cat_str(b, n, " round ");
    n = usys_cat_u32(b, n, round);
    n = usys_cat_str(b, n, "/");
    n = usys_cat_u32(b, n, rounds);
    n = usys_cat_str(b, n, " ");
    n = usys_cat_str(b, n, label);
    n = usys_cat_str(b, n, " ");
    n = usys_cat_u32(b, n, value);
    n = usys_cat_str(b, n, "\n");
    usys_write(b, n);
}

// program entry must be first in the image
#define PROG_ENTRY __attribute__((section(".text.entry")))