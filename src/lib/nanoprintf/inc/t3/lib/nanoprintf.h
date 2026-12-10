#pragma once


#define NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_BINARY_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS 0



#include "t3/__private/nanoprintf.h"


typedef struct __npf_stream_putc_ctx {
    void *dst;       // moving cursor; advances on each write while len > 0.
    size_t len;      // remaining capacity; decrements on each successful write.
    size_t cur;
} npf_stream_putc_ctx_t;

typedef struct __npf_stream_cnt_putc_ctx {
    npf_putc pc;
    void *ctx;
    int n;
} npf_stream_cnt_putc_ctx_t;