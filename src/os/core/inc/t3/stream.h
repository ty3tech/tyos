#pragma once

#include "t3/core.h"
#include "t3/hal/stream.h"


typedef enum {
    STREAM_TYPE_UNKNOWN,
    STREAM_TYPE_UART,
    STREAM_TYPE_SPI,
    STREAM_TYPE_I2C,
    STREAM_TYPE_OTHER,
} stream_type_t;


typedef struct __stream_provider {
    stream_t*(*get_stream)(struct __stream_provider* provider);
    stream_type_t stream_type;
    void *impl;
} stream_provider_t;


void stream_init(stream_t *stream);
len_t stream_read_to_end(stream_t *stream, bytes_t *dest);