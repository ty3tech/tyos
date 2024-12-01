#pragma once


#include "t3_common.h"


// TODO: different name for this? just buf_t? bin_t? buffer_t would too easily conflict...
typedef struct {
    void *buf;
    len_t size;
    bool allocd;
    // TODO: do we need to track datatype?
    datatype_t datatype;
} ibuf_t;

// TODO: do we still need bytes_t and blob_t? can we just use ibuf_t?
typedef struct {
    byte_t *buf;
    len_t size;
    bool allocd;
    ibuf_t *ibuf;
} bytes_t;

typedef struct {
    char *buf;
    len_t size;
    bool allocd;
    ibuf_t *ibuf;
} blob_t;