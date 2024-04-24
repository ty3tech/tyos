#pragma once

#include "t3/hal/core.h"


typedef enum {
    STREAM_CAPS_READ = 1,
    STREAM_CAPS_WRITE = 2,
} stream_caps_t;

struct __stream;

// TODO: should return byte? or allow for error code?
typedef int(*stream_read_byte_t)(struct __stream *stream);
typedef int(*stream_write_byte_t)(struct __stream *stream, byte_t b);

typedef struct __stream {
    void *input;
    void *output;
    stream_caps_t caps;
    stream_read_byte_t read;
    stream_write_byte_t write;
    void *impl;
} stream_t;