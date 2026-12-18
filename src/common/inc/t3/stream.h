#pragma once


#include "t3_common.h"
#include "t3/bin.h"
#include "t3/events.h"
#include "t3/log.h"

typedef struct __stream stream_t;

typedef enum __stream_caps {
    STREAM_CAPS_NONE = 0,
    STREAM_CAPS_READ = 1,
    STREAM_CAPS_WRITE = 2,
    STREAM_CAPS_SEEK = 4,
    STREAM_CAPS_FLUSH = 8,
    STREAM_CAPS_ERASE = 16,
    STREAM_CAPS_DISPOSE = 32,
} stream_caps_t;

typedef enum {
    STREAM_STATE_UNINITIALIZED,
    STREAM_STATE_INITIALIZED,
    STREAM_STATE_IDLE,
    STREAM_STATE_READING,
    STREAM_STATE_WRITING,
    STREAM_STATE_ERROR,
    STREAM_STATE_DISPOSED,
    // the writing side was closed and everything that was written has been read. no more
    // data will ever come. see stream_is_ended. only streams that can be closed get here.
    STREAM_STATE_ENDED,
} stream_state_t;

typedef enum {
    STREAM_BEHAVIOR_BLOCK_WAIT,
    STREAM_BEHAVIOR_BLOCK_TIMEOUT,
    STREAM_BEHAVIOR_AVAILABLE,
    STREAM_BEHAVIOR_ALL_OR_NOTHING,
} stream_behavior_t;

typedef enum {
    STREAM_TYPE_UNKNOWN,
    STREAM_TYPE_RAM,
    STREAM_TYPE_STORAGE,
    STREAM_TYPE_UART,
    STREAM_TYPE_SPI,
    STREAM_TYPE_I2C,
    STREAM_TYPE_OTHER,
} stream_type_t;

extern id32_t STREAM_EVENT_READ;
extern id32_t STREAM_EVENT_WRITE;
extern id32_t STREAM_EVENT_TX;
extern id32_t STREAM_EVENT_RX;
extern id32_t STREAM_EVENT_SEEK;
extern id32_t STREAM_EVENT_END_OF_STREAM;
extern id32_t STREAM_EVENT_ERROR;


typedef bool(*stream_caps_handler_t)(struct __stream *stream);

extern stream_caps_handler_t stream_caps_true;
extern stream_caps_handler_t stream_caps_false;

// TODO: it's sometimes difficult to discern which stream channel to reference
// since 'writing' or 'transmitting' seem like an 'output' operation, but
// to the stream, it's an 'input' operation. So, we need to be careful with
// the naming of these channels to avoid confusion.
// WRITE/TX and READ/RX are synonyms to help clarify this, they can be used interchangeably.
typedef enum {
    STREAM_CHANNEL_ALL,
    STREAM_CHANNEL_ANY,
    STREAM_CHANNEL_NONE,
    STREAM_CHANNEL_INPUT,
    STREAM_CHANNEL_WRITE = STREAM_CHANNEL_INPUT,
    STREAM_CHANNEL_TX = STREAM_CHANNEL_INPUT,
    STREAM_CHANNEL_OUTPUT,
    STREAM_CHANNEL_READ = STREAM_CHANNEL_OUTPUT,
    STREAM_CHANNEL_RX = STREAM_CHANNEL_OUTPUT,
} stream_channel_t;

typedef enum {
    STREAM_POLARITY_RX_READ_TX_WRITE,
    STREAM_POLARITY_TX_READ_RX_WRITE,
} stream_polarity_t;

typedef struct {
    ticks_t timeout; // TODO: separate rx/tx timeouts?
    stream_caps_t caps;
    flags8_t flags;
    stream_type_t stream_type;
    stream_behavior_t read_behavior;
    stream_behavior_t write_behavior;
    bool resizeable;
    bool auto_expand;
    data_direction_t read_direction;
    data_direction_t write_direction;
    stream_polarity_t polarity;
    ptr_t owner;
} stream_config_t;

// TODO: add stream_events to stream so we aren't allocating events at runtime
// for every stream created? downside is that unused events will still consume memory.
typedef struct {
    event_t read_rx;
    event_t write_tx;
    event_t seek;
    event_t end_of_stream;
    event_t error;
} stream_events_t;

#define STREAM_CONFIG_DEFAULTS \
    .timeout = 0, \
    .caps = STREAM_CAPS_NONE, \
    .flags = 0, \
    .read_behavior = STREAM_BEHAVIOR_ALL_OR_NOTHING, \
    .write_behavior = STREAM_BEHAVIOR_ALL_OR_NOTHING, \
    .resizeable = false, \
    .auto_expand = false, \
    .read_direction = DATA_DIRECTION_FORWARD, \
    .write_direction = DATA_DIRECTION_FORWARD, \
    .polarity = STREAM_POLARITY_RX_READ_TX_WRITE, \
    .owner = NULL
#define STREAM_CONFIG(...) CONFIG(stream_config_t, STREAM_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))

// void stream_config_init(stream_config_t *cfg) {
//     cfg->caps = STREAM_CAPS_NONE;
//     cfg->timeout = 0;
//     cfg->resizeable = false;
//     cfg->auto_expand = false;
//     cfg->resizeable = false;
//     cfg->read_behavior = STREAM_BEHAVIOR_ALL_OR_NOTHING;
//     cfg->write_behavior = STREAM_BEHAVIOR_ALL_OR_NOTHING;
//     cfg->read_direction = DATA_DIRECTION_FORWARD;
//     cfg->write_direction = DATA_DIRECTION_FORWARD;
//     cfg->polarity = STREAM_POLARITY_RX_READ_TX_WRITE;
// }

// TODO: should return byte? or allow for error code?
// the stream_t instance functions below should match these typedef delegates, but we're 
// making them non-typedef so their signatures can be viewed in the IDE
// so if these change, the instance functions need to be updated as well
typedef code_t(*stream_read_byte_t)(struct __stream *stream, void *b);
typedef code_t(*stream_write_byte_t)(struct __stream *stream, void *b);
typedef len_t(*stream_read_t)(struct __stream *stream, void *pdata, len_t size);
typedef code_t(*stream_write_t)(struct __stream *stream, void *pdata, len_t size);

typedef struct __stream {
    // input | write | tx | transmit channel
    void *input;
    // output | read | rx | receive channel
    void *output;
#if OS_CAPS(CORE_EVENTS)
    event_manager_t events; // TODO: implement read/write events here instead of through irq?
#endif
    stream_config_t cfg;
    stream_state_t state;
    void *owner; // TODO: owner of the stream? to prevent any other components from disposing it?
    
    // TODO: should these be read/write, or send/receive?
    code_t(*begin_op)(struct __stream *stream, stream_channel_t channel);
    code_t(*end_op)(struct __stream *stream, stream_channel_t channel);
    code_t(*read_byte)(struct __stream *stream, void *b); 
    code_t(*write_byte)(struct __stream *stream, void *b);
    vlen_t(*read)(struct __stream *stream, void *pdata, len_t size);
    vlen_t (*read_to_end)(struct __stream *stream, ibuf_t *dest);
    code_t(*write)(struct __stream *stream, void *pdata, len_t size);
    // TODO: seek, get_len, etc. need to be input/output specific because they can vary...
    code_t(*seek)(struct __stream *stream, stream_channel_t channel, len_t pos, void **pout);
    bool(*can_read)(struct __stream *stream);
    bool(*can_write)(struct __stream *stream);
    bool(*can_erase)(struct __stream *stream);
    bool(*can_seek)(struct __stream *stream, stream_channel_t channel);
    bool(*can_flush)(struct __stream *stream);
    vlen_t(*get_len)(struct __stream *stream, stream_channel_t channel);
    index_t(*get_pos)(struct __stream *stream, stream_channel_t channel);
    vlen_t(*get_size)(struct __stream *stream, stream_channel_t channel);
    code_t(*set_pos)(struct __stream *stream, stream_channel_t channel, len_t pos);
    code_t(*flush)(struct __stream *stream);
    code_t(*erase)(struct __stream *stream, len_t pos, len_t size);
    code_t(*dispose)(struct __stream *stream);
    // optional: the writer is done. readers get what is left and then the end of the
    // stream. NULL for streams that have no end (a uart).
    code_t(*close)(struct __stream *stream);
    impl_t impl;
    // TODO: add atomic support for stream operations to prevent race conditions when multiple threads are reading/writing to the same stream?
#if OS_CAPS(CORE_ATOMIC)
#if CFG_CORE_STREAM_ATOMIC_OPS
    lock_t lock;
#endif
#endif
} stream_t;

#if OS_CAPS(CORE_LOG)
typedef struct {
    ilog_writer_t base;
    stream_t *stream;
} istream_log_writer_t;
#endif


typedef struct {
    stream_t *stream;
    id32_t event_id;
    code_t code;
    len_t len;
    void *src;
    void *result;
    bool is_irq;
} stream_event_args_t;
