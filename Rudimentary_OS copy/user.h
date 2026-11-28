#pragma once
// helpers for user programs: no globals, everything inline

#include "common.h"
#include "O5.h"

#define USYS_MAGIC 0x08050000

static inline isize usys_call(u32 num, u32 a0, u32 a1, u32 a2) {
    register u32 r0 __asm__("a0") = a0;
    register u32 r1 __asm__("a1") = a1;
    register u32 r2 __asm__("a2") = a2;
    register u32 r7 __asm__("a7") = num | USYS_MAGIC;
    __asm__ volatile("ecall" : "+r"(r0), "+r"(r1) : "r"(r2), "r"(r7) : "memory");
    return (isize) r0;
}

static inline void usys_write(const char *s, u32 len) {
    usys_call(O5_CALL_WRITE, O5_IN, (u32) s, len);
}

static inline void usys_puts(const char *s) {
    u32 n = 0;
    while (s[n] != '\0')
        n += 1;
    usys_write(s, n);
}

static inline void usys_put_u32(u32 v) {
    char buf[11];
    u32 i = 11;
    do {
        i -= 1;
        buf[i] = (char) ('0' + v % 10);
        v /= 10;
    } while (v != 0);
    usys_write(buf + i, 11 - i);
}

// CP1: FINI shuts the machine down. CP2 replaces this with a real exit call.
static inline __attribute__((noreturn)) void usys_exit(void) {
    usys_call(O5_CALL_FINI, 0, 0, 0);
    for (;;) { }
}

// program entry must be first in the image
#define PROG_ENTRY __attribute__((section(".text.entry")))