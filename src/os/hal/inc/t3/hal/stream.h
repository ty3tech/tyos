#pragma once

#include "t3/hal/core.h"
#include "t3/hal/time.h"
#include "t3/hal/irq.h"


typedef enum {
    STREAM_CAPS_READ = 1,
    STREAM_CAPS_WRITE = 2,
} stream_caps_t;

typedef enum {
    STREAM_STATE_UNINITIALIZED,
    STREAM_STATE_INITIALIZED,
    STREAM_STATE_IDLE,
    STREAM_STATE_READING,
    STREAM_STATE_WRITING,
    STREAM_STATE_ERROR,
    STREAM_STATE_DISPOSED,
} stream_state_t;

typedef enum {
    STREAM_BEHAVIOR_BLOCK_WAIT,
    STREAM_BEHAVIOR_BLOCK_TIMEOUT,
    STREAM_BEHAVIOR_AVAILABLE,
    STREAM_BEHAVIOR_ALL_OR_NOTHING,
} stream_behavior_t;

extern id32_t STREAM_EVENT_READ;
extern id32_t STREAM_EVENT_WRITE;
extern id32_t STREAM_EVENT_TX;
extern id32_t STREAM_EVENT_RX;
extern id32_t STREAM_EVENT_SEEK;
extern id32_t STREAM_EVENT_END_OF_STREAM;
extern id32_t STREAM_EVENT_ERROR;

struct __stream;

// TODO: should return byte? or allow for error code?
typedef code_t(*stream_read_byte_t)(struct __stream *stream, void *b);
typedef code_t(*stream_write_byte_t)(struct __stream *stream, void *b);
typedef len_t(*stream_read_t)(struct __stream *stream, void *pdata, len_t size);
typedef code_t(*stream_write_t)(struct __stream *stream, void *pdata, len_t size);

typedef bool(*stream_caps_handler_t)(struct __stream *stream);

extern stream_caps_handler_t stream_caps_true;
extern stream_caps_handler_t stream_caps_false;

typedef struct {
    ticks_t timeout; // TODO: separate rx/tx timeouts?
    stream_caps_t caps;
    flags8_t flags;
    stream_behavior_t read_behavior;
    stream_behavior_t write_behavior;
    bool resizeable;
} stream_config_t;

typedef struct __stream {
    void *input; // TODO: rename these to rx/tx for clarity?
    void *output;
#if OS_CAPS(CORE_EVENTS)
    event_manager_t events; // TODO: implement read/write events here instead of through irq?
#endif
    stream_config_t cfg;
    stream_state_t state;
    // making these function pointers non-typedef so their signatures can be viewed in the IDE
    // TODO: change read/write byte to take void* instead of byte* for ease of use
    code_t(*read_byte)(struct __stream *stream, void *b); // TODO: should these be read/write, or send/receive?
    code_t(*write_byte)(struct __stream *stream, void *b);
    len_t(*read)(struct __stream *stream, void *pdata, len_t size);
    len_t (*read_to_end)(struct __stream *stream, bytes_t *dest);
    code_t(*write)(struct __stream *stream, void *pdata, len_t size);
    code_t(*seek)(struct __stream *stream, len_t pos, void **pout);
    bool(*can_read)(struct __stream *stream);
    bool(*can_write)(struct __stream *stream);
    bool(*can_seek)(struct __stream *stream);
    len_t(*get_length)(struct __stream *stream);
    prop(len_t, __stream, pos);
    impl_t impl;
} stream_t;

typedef struct {
    stream_t *stream;
    id32_t event_id;
    code_t code;
    len_t len;
    void *src;
    void *result;
    bool is_irq;
} stream_event_args_t;

extern void stream_init(stream_t *stream);
extern code_t stream_write(stream_t *stream, void *pdata, len_t size);
extern len_t stream_read(stream_t *stream, void *pdata, len_t size);