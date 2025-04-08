#pragma once


#include "t3_common.h"
#include "t3/log.h"

typedef enum {
    // the default behavior is to throw an error if the data bounds are exceeded
    DATABOUNDS_ERROR,
    // the data bounds are automatically expanded to fit the new data
    DATABOUNDS_EXPAND,
    // the data bounds are automatically wrapped around to the beginning of the data
    DATABOUNDS_WRAP,
    DATABOUNDS_TRUNCATE,
} databounds_behavior_t;

typedef enum {
    DATA_DIRECTION_FORWARD,
    DATA_DIRECTION_REVERSE,
} data_direction_t;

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

#if OS_CAPS(CORE_LOG)
typedef struct {
    ilog_writer_t base;
    ibuf_t *buf;
} ibuf_log_writer_t;
#endif