#pragma once

// https://github.com/liteserver/binn

#include "t3/core.h"
#include "t3/lib/binn/binn.h"

typedef enum {
    SERIALIZER_STATE_IDLE,
    SERIALIZER_STATE_BEGIN_READ,
    SERIALIZER_STATE_BEGIN_WRITE,
    SERIALIZER_STATE_WRITE,
    SERIALIZER_STATE_READ,
    SERIALIZER_STATE_ERROR,
} serializer_state_t;

typedef struct {
    bytes_t *data;
    int pos;
} bin_reader_t;

typedef struct {
    bytes_t *data; // the backend storage buffer for the serializer
    bytes_t obj; // the current object being serialized/deserialized
    unsigned int pos;
    binn binn;
    serializer_state_t state;
} serializer_t;


void serializer_init(serializer_t *self, bytes_t *data);
code_t serializer_begin_write(serializer_t *self, unsigned int size);
bytes_t *serializer_end_write(serializer_t *self);
code_t serializer_write(serializer_t *self, const char *name, int data_type, void *pvalue, unsigned int size);
code_t serializer_begin_read(serializer_t *self, bytes_t *data);
code_t serializer_read(serializer_t *self, const char *key, int type, void *pvalue);
code_t serializer_end_read(serializer_t *self);
