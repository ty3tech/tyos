#pragma once

// https://github.com/liteserver/binn

#include "t3/core.h"
#include "t3/core/bin.h"
#include "t3/core/events.h"
#include "t3/runtime.h"
#include "ids.h"


typedef enum {
	NAMING_SCHEME_AUTO,
	NAMING_SCHEME_CAMEL_CASE,
	NAMING_SCHEME_PASCAL_CASE,
	NAMING_SCHEME_SNAKE_CASE,
	NAMING_SCHEME_KEBAB_CASE,
	NAMING_SCHEME_UPPER_SNAKE_CASE,
	NAMING_SCHEME_UPPER_KEBAB_CASE,
} naming_scheme_t;


#if OS_CAPS(CORE_SERIALIZATION)


// TODO: rename to runtime.h? move all runtime-related stuff here?


#define SFIELD(_name, _type, _size) \
    { .name = _name, .type = _type, .size = _size, .len = 1, .pvalue = NULL, .runtime_obj = NULL }
#define SARRAY(_name, _type, _size) \
    { .name = _name, .type = _type, .size = _size, .len = 0, .pvalue = NULL, .runtime_obj = NULL }


struct __serialized_field;
struct __serialized_fields;

typedef enum {
    SERIALIZER_STATE_UNINITIALIZED,
    SERIALIZER_STATE_IDLE,
    SERIALIZER_STATE_CANCELED,
    SERIALIZER_STATE_BEGIN_READ,
    SERIALIZER_STATE_BEGIN_WRITE,
    SERIALIZER_STATE_WRITE,
    SERIALIZER_STATE_READ,
    SERIALIZER_STATE_ERROR,
    SERIALIZER_STATE_DISPOSED,
} serializer_state_t;



typedef struct __serialized_field {
    const char *name;
    datatype_t type;
    len_t size;
    len_t len;
    void *pvalue;
    runtime_obj_t *runtime_obj;
} serialized_field_t;

typedef struct __serialized_fields {
    serialized_field_t *fields;
    len_t count;
} serialized_fields_t;

typedef struct __serializer_job_fields {
    serialized_field_t **fields;
    len_t count;
    bool cur_field_is_array;
    len_t cur_array_remain;
    int cur_field_index;
    struct __serializer_job_fields *parent;
    datatype_len_t next_len;
    void *cur_obj;
    len_t cur_field_pos;
    len_t cur_field_size;
} serializer_job_fields_t;

typedef struct {
    id32_t id;
    len_t pos;
    len_t size;
    serializer_job_fields_t *job_fields;
    runtime_obj_t *runtime_obj;
    bool is_finished;
#if OS_CAPS(CORE_TIME)
    ticks_t start_ticks;
    ticks_t updated_ticks;
#endif
} serializer_job_t;

typedef struct {
    serializer_job_t rx_job;
    serializer_job_t tx_job;
    bytes_t *data; // the backend storage buffer for the serializer
    stream_t *reader; // the stream to read/write data from/to
    stream_t *writer; // the stream to read/write data from/to
    bytes_t obj; // the current object being serialized/deserialized
    serializer_state_t state;
#if OS_CAPS(CORE_EVENTS)
    event_t on_async_read_field;
    event_t on_job_finished;
    event_t on_job_canceled;
    bool is_async;
#endif
    bool post_process_jobs;
    bool auto_reset_jobs;
} serializer_t;



len_t serialized_fields_size(serialized_fields_t *fields);
len_t runtime_obj_size(runtime_obj_t *runtime_obj);

void serializer_init(serializer_t *self, bytes_t *data, stream_t *reader, stream_t *writer);
void *serializer_get_obj(serializer_t *self, len_t start_offset);
void serializer_cancel_job(serializer_t *self, serializer_job_t *job);
void serializer_reset_job(serializer_t *self, serializer_job_t *job);
void serializer_finish_job(serializer_t *self, serializer_job_t *job);

bool serializer_is_writing(serializer_t *self);
code_t serializer_begin_write(serializer_t *self, len_t size);
code_t serializer_begin_write_obj(serializer_t *self, runtime_obj_t *runtime_obj);
code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size, len_t len);
code_t serializer_write_field(serializer_t *self, serialized_field_t *field);
code_t serializer_write_fields(serializer_t *self, serialized_fields_t *fields);
code_t serializer_end_write(serializer_t *self);

bool serializer_is_reading(serializer_t *self);
code_t serializer_begin_read(serializer_t *self);
code_t serializer_begin_read_obj(serializer_t *self, runtime_obj_t *runtime_obj);
code_t serializer_continue_read(serializer_t *self);
code_t serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size);
code_t serializer_read_field(serializer_t *self, serialized_field_t *field);
code_t serializer_read_fields(serializer_t *self, serialized_fields_t *fields);
code_t serializer_read_obj(serializer_t *self, runtime_obj_t *runtime_obj);
code_t serializer_end_read(serializer_t *self);

#endif