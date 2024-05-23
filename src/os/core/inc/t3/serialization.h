#pragma once

// https://github.com/liteserver/binn

#include "t3/core.h"
#include "t3/bin.h"
#include "t3/events.h"
#include "t3/lib/binn/binn.h"
#include "ids.h"


#define SERIALIZER_HEADER_SIZE 4

typedef enum {
    SERIALIZER_STATE_UNINITIALIZED,
    SERIALIZER_STATE_IDLE,
    SERIALIZER_STATE_BEGIN_READ,
    SERIALIZER_STATE_BEGIN_WRITE,
    SERIALIZER_STATE_WRITE,
    SERIALIZER_STATE_READ,
    SERIALIZER_STATE_ERROR,
    SERIALIZER_STATE_DISPOSED,
} serializer_state_t;

typedef struct {
    const char *name;
    datatype_t type;
    len_t size;
    len_t len;
    void *pvalue;
} serialized_field_t;

typedef struct {
    serialized_field_t *fields;
    len_t count;
} serialized_fields_t;

typedef struct __serializer_job_fields {
    serialized_field_t **fields;
    len_t count;
} serializer_job_fields_t;

typedef struct {
    id32_t id;
    len_t pos;
    len_t size;
    // serialized_fields_t *fields;
    serializer_job_fields_t job_fields;
    // len_t job_fields_count;
    // int job_field_index;
    int cur_field_index;
    len_t cur_field_pos;
    len_t cur_field_size;
    bool is_finished;
    datatype_len_t __next_len;
} serializer_job_t;

typedef struct {
    serializer_job_t job;
    bytes_t *data; // the backend storage buffer for the serializer
    stream_t *reader; // the stream to read/write data from/to
    stream_t *writer; // the stream to read/write data from/to
    bytes_t obj; // the current object being serialized/deserialized
    serializer_state_t state;
    event_t on_async_read_field;
    bool is_async;
} serializer_t;


len_t serialized_fields_size(serialized_fields_t *fields);

void serializer_init(serializer_t *self, bytes_t *data, stream_t *reader, stream_t *writer);
code_t serializer_begin_write(serializer_t *self, len_t size);
code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size, len_t len);
code_t serializer_write_field(serializer_t *self, serialized_field_t *field);
code_t serializer_write_fields(serializer_t *self, serialized_fields_t *fields);
bytes_t *serializer_end_write(serializer_t *self);
code_t serializer_begin_read(serializer_t *self);
code_t serializer_continue_read(serializer_t *self);
code_t serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size);
code_t serializer_read_field(serializer_t *self, serialized_field_t *field);
code_t serializer_read_fields(serializer_t *self, serialized_fields_t *fields);
code_t serializer_end_read(serializer_t *self);
void *serializer_get_obj(serializer_t *self, len_t start_offset);
void serializer_cancel_job(serializer_t *self);
