#pragma once

#include "common.h"

#define O5_SUCCESS      0
#define O5_ERR_INVALID -1       // unknown call / bad magic
#define O5_ERR_FAULT   -2       // pointer outside the caller's memory

#define O5_IN	0
#define O5_OUT	1

// upper 16 bits of a7 mark an O5 call, lower 16 bits are the call number
#define O5_MAGIC          0x08050000
#define O5_MAGIC_MASK     0xFFFF0000
#define O5_NUM_MASK       0x0000FFFF

#define O5_CALL_FINI      0x01      // shut the whole machine down
#define O5_CALL_EXIT      0x02      // end the calling process
#define O5_CALL_YIELD     0x03      // give up the rest of the time slice
#define O5_CALL_PID       0x04      // value = pid of caller
#define O5_CALL_READ      0x1A
#define O5_CALL_WRITE     0x1B      // a0 = port, a1 = num_bytes, a2 = ptr
#define O5_CALL_INFO      0x2A

// results come back in a0 = status, a1 = value
struct o5ret {
    isize status;
    isize value;
};
typedef struct o5ret o5ret_t;

void o5_fini();
o5ret_t o5_read(u32 port, u32 num_bytes, u8 *ptr_bytes);
o5ret_t o5_write(u32 port, u32 num_bytes, u8 *ptr_bytes);
o5ret_t o5_info();