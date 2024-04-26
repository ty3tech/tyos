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
typedef int(*stream_read_t)(struct __stream *stream, byte_t *buf, unsigned int len);
typedef int(*stream_write_t)(struct __stream *stream, byte_t *buf, unsigned int len);

typedef struct __stream {
    void *input;
    void *output;
    stream_caps_t caps;
    stream_read_byte_t read_byte;
    stream_write_byte_t write_byte;
    stream_read_t read;
    stream_write_t write;
    void *impl;
} stream_t;



int stream_write(stream_t *stream, byte_t *buf, unsigned int len);
int stream_read(stream_t *stream, byte_t *buf, unsigned int len);