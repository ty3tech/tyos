#include "t3/math.h"
#include "t3/core/stream.h"
#include "t3/core/events.h"
#include "t3/core/bin.h"
#include "t3/core/atomic.h"
#include "t3/lib/nanoprintf.h"


#define STREAM_TRANSFER_BUF_SIZE 32

// TODO: need to pick one term to use for read/write, tx/rx, etc. because they are the same event
id32_t STREAM_EVENT_READ = 0x0501;
id32_t STREAM_EVENT_WRITE = 0x0502;
id32_t STREAM_EVENT_TX = 0x0503;
id32_t STREAM_EVENT_RX = 0x0504;
id32_t STREAM_EVENT_SEEK = 0x0505;
id32_t STREAM_EVENT_END_OF_STREAM = 0x0506;
id32_t STREAM_EVENT_ERROR = 0x0507;




/******** NANOPRINTF *********/

static void npf_streamputc(int c, void *ctx) {
    npf_stream_putc_ctx_t *bpc = (npf_stream_putc_ctx_t *)ctx;
    if (bpc->cur < bpc->len) { 
        ((stream_t*)bpc->dst)->write_byte(bpc->dst, &c); 
        bpc->cur++;
    }
}

code_t npf_begin_stream(npf_stream_putc_ctx_t *bufputc_ctx, npf_stream_cnt_putc_ctx_t *pc_cnt, stream_t *stream, len_t streamsz) {
    validate(stream != NULL);

    if (bufputc_ctx) {
        bufputc_ctx->dst = stream;
        // a stream over a buffer or a storage range ends somewhere, and the text is cut off
        // there. a stream to a device (uart, spi, ...) has no end: its size and position
        // are those of a ring buffer that is drained while it is written, and using them
        // as a limit cut lines short whenever the ring's write position was near its end.
        bool has_end = stream->cfg.stream_type == STREAM_TYPE_UNKNOWN || 
            stream->cfg.stream_type == STREAM_TYPE_RAM || 
            stream->cfg.stream_type == STREAM_TYPE_STORAGE;
        if (stream->cfg.auto_expand || (!has_end && streamsz == 0)) {
            bufputc_ctx->len = SIZE_MAX;
            bufputc_ctx->cur = 0;
            if (pc_cnt != NULL) {
                pc_cnt->pc = npf_streamputc;
                pc_cnt->ctx = bufputc_ctx;
                pc_cnt->n = 0;
            }
            return CODE_SUCCESS;
        } else {
            bufputc_ctx->len = (streamsz > 0 ? streamsz : 
                (stream->can_seek(stream, STREAM_CHANNEL_WRITE) ? stream->get_size(stream, STREAM_CHANNEL_WRITE) : 
                SIZE_MAX));
        }
        bufputc_ctx->cur = (stream->can_seek(stream, STREAM_CHANNEL_WRITE) ? stream->get_pos(stream, STREAM_CHANNEL_WRITE) : 0);
    }

    if (pc_cnt != NULL) {
        pc_cnt->pc = npf_streamputc;
        pc_cnt->ctx = bufputc_ctx;
        pc_cnt->n = 0;
    }
    
    return CODE_SUCCESS;
}

int npf_vnstreamf(stream_t *stream, bool terminate, len_t streamsz, char const *format, va_list vlist) {
    if (stream == NULL) {
        error(CODE_NULL_REF, "npf_vnstreamf: stream cannot be NULL");
    }
    
    npf_stream_putc_ctx_t bufputc_ctx;
    npf_begin_stream(&bufputc_ctx, NULL, stream, streamsz);

    npf_putc const pc = npf_streamputc;
    int const n = npf_vpprintf(pc, &bufputc_ctx, format, vlist);

    if (terminate) {
        if (!stream->can_write(stream)) {
            error(CODE_STREAM_NOT_WRITABLE, "npf_vnstreamf: failed to terminate str - stream not writable");
        } else {
            if_not_try(stream->write_byte(stream, (void*)"\0")) {
                error(_os_code, "npf_vnstreamf: failed to terminate str");
            }
        }
    }

    return n;
}

int npf_streamf(stream_t *stream, bool terminate, const char *format, ...) {
    va_list val;
    va_start(val, format);
    int const rv = npf_vnstreamf(stream, terminate, 0, format, val);
    va_end(val);
    return rv;
}

int npf_nstreamf(stream_t *stream, bool terminate, len_t streamsz, const char *format, ...) {
    va_list val;
    va_start(val, format);
    int const rv = npf_vnstreamf(stream, terminate, streamsz, format, val);
    va_end(val);
    return rv;
}

int npf_vstreamf(stream_t *stream, bool terminate, char const *format, va_list vlist) {
    return npf_vnstreamf(stream, terminate, 0, format, vlist);
}




/********* STREAM *********/

static code_t __stream_begin_op(stream_t *self, stream_channel_t channel) {
#if OS_CAPS(CORE_ATOMIC)
#if CFG_CORE_STREAM_ATOMIC_OPS
    try_fail(lock_acquire(&self->lock, self));
#endif
#endif
    return CODE_SUCCESS;
}

static code_t __stream_end_op(stream_t *self, stream_channel_t channel) {
#if OS_CAPS(CORE_ATOMIC)
#if CFG_CORE_STREAM_ATOMIC_OPS
    try_fail(lock_release(&self->lock, self));
#endif
#endif
    return CODE_SUCCESS;
}

static bool __stream_caps_false(stream_t *self) {
    return false;
}

static bool __stream_caps_true(stream_t *self) {
    return true;
}

static bool __stream_seek_false(stream_t *self, stream_channel_t channel) {
    return false;
}

static bool __stream_can_read(stream_t *self) {
    return has_flags(self->cfg.caps, STREAM_CAPS_READ) && (self->read != NULL || self->read_byte != NULL || self->read_to_end != NULL);
}

static bool __stream_can_write(stream_t *self) {
    return has_flags(self->cfg.caps, STREAM_CAPS_WRITE) && (self->write != NULL || self->write_byte != NULL);
}

static bool __stream_can_seek(stream_t *self, stream_channel_t channel) {
    bool has_caps = has_flags(self->cfg.caps, STREAM_CAPS_SEEK) && self->seek != NULL;

    if (!has_caps) {
        return false;
    }

    if (channel == STREAM_CHANNEL_ALL) {
        return self->input != NULL && self->output != NULL;
    } else if (channel == STREAM_CHANNEL_ANY) {
        return self->input != NULL || self->output != NULL;
    } else if (channel == STREAM_CHANNEL_INPUT) {
        return self->input != NULL;
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        return self->output != NULL;
    } else {
        return false;
    }
}

static bool __stream_can_flush(stream_t *self) {
    return has_flags(self->cfg.caps, STREAM_CAPS_FLUSH) && self->flush != NULL;
}

static code_t __stream_dispose(stream_t *self) {
    // if (self->input != NULL) {
    //     self->input->dispose(self->input);
    // }
    // if (self->output != NULL) {
    //     self->output->dispose(self->output);
    // }
    // if (self->impl != NULL) {
    //     mem_free(self->impl);
    // }
    self->state = STREAM_STATE_UNINITIALIZED;
    return CODE_SUCCESS;
}

stream_caps_handler_t stream_caps_true = __stream_caps_true;
stream_caps_handler_t stream_caps_false = __stream_caps_false;

void stream_config_init(stream_config_t *cfg) {
    cfg->caps = STREAM_CAPS_NONE;
    cfg->timeout = 0;
    cfg->resizeable = false;
    cfg->auto_expand = false;
    cfg->resizeable = false;
    cfg->read_behavior = STREAM_BEHAVIOR_BLOCK_WAIT;
    cfg->write_behavior = STREAM_BEHAVIOR_BLOCK_WAIT;
    cfg->read_direction = DATA_DIRECTION_FORWARD;
    cfg->write_direction = DATA_DIRECTION_FORWARD;
    cfg->polarity = STREAM_POLARITY_RX_READ_TX_WRITE;
}

WEAK code_t stream_init(stream_t *self, stream_config_t *cfg) {
    validate_not_null(self);

    if (cfg != NULL) {
        self->cfg = *cfg;
    } else {
        stream_config_init(&self->cfg);
    }
    // not cfg->owner: cfg may be NULL
    self->owner = self->cfg.owner;
    self->close = NULL;
    self->input = NULL;
    self->output = NULL;
    self->begin_op = __stream_begin_op;
    self->end_op = __stream_end_op;
    // TODO: leave NULL any function pointers that are not explicitly implemented for this stream type
    // and encourage calls to go through the public API functions like stream_can_read, stream_can_write, etc.
    // which will determine the correct course.
    // Defaulting these to NULL will likely break code in other areas that expect these capabilities to be present.
    self->can_read = __stream_can_read;
    self->can_write = __stream_can_write;
    self->can_seek = __stream_can_seek;
    self->can_flush = __stream_can_flush;
    self->read_byte = NULL;
    self->write_byte = NULL;
    self->read = stream_read;
    self->read_to_end = stream_read_to_end;
    self->write = stream_write;
    self->seek = NULL;
    self->get_len = NULL;
    self->impl = NULL;
    self->state = STREAM_STATE_UNINITIALIZED;
    self->get_pos = NULL;
    self->set_pos = NULL;
    self->get_size = NULL;
    self->flush = NULL;
    self->dispose = __stream_dispose;
#if OS_CAPS(CORE_EVENTS)
    event_manager_config_t em_cfg = EVENT_MANAGER_CONFIG();
    em_cfg.auto_create_events = true;
    em_cfg.event_id_type = HASHTABLE_KEY_PTR;
    try_fail(event_manager_init(&self->events, &em_cfg));
#endif
    // TODO: add atomic support for stream operations to prevent race conditions when multiple threads are reading/writing to the same stream?
#if OS_CAPS(CORE_ATOMIC)
#if CFG_CORE_STREAM_ATOMIC_OPS
    try_fail(lock_initialize(&self->lock, self));
#endif
#endif
    return CODE_SUCCESS;
}


bool stream_can_read(stream_t *stream) {
    if (stream == NULL) {
        return false;
    }
    if (stream->can_read != NULL && stream->can_read != stream_can_read) {
        return stream->can_read(stream);
    } else {
        // infer from stream caps
        return has_all_flags(stream->cfg.caps, STREAM_CAPS_READ);
    }
}

bool stream_can_write(stream_t *stream) {
    if (stream == NULL) {
        return false;
    }
    if (stream->can_write != NULL && stream->can_write != stream_can_write) {
        return stream->can_write(stream);
    } else {
        // infer from stream caps
        return has_all_flags(stream->cfg.caps, STREAM_CAPS_WRITE);
    }
}

bool stream_can_seek(stream_t *stream, stream_channel_t channel) {
    if (stream == NULL) {
        return false;
    }
    if (stream->can_seek != NULL && stream->can_seek != stream_can_seek) {
        return stream->can_seek(stream, channel);
    } else {
        // infer from stream caps
        return has_all_flags(stream->cfg.caps, STREAM_CAPS_SEEK);
    }
}

bool stream_can_flush(stream_t *stream) {
    if (stream == NULL) {
        return false;
    }
    if (stream->can_flush != NULL && stream->can_flush != stream_can_flush) {
        return stream->can_flush(stream);
    } else {
        // infer from stream caps
        return has_all_flags(stream->cfg.caps, STREAM_CAPS_FLUSH);
    }
}

bool stream_can_erase(stream_t *stream) {
    if (stream == NULL) {
        return false;
    }
    if (stream->can_erase != NULL && stream->can_erase != stream_can_erase) {
        return stream->can_erase(stream);
    } else {
        // infer from stream caps
        return has_all_flags(stream->cfg.caps, STREAM_CAPS_ERASE);
    }
}

#define __validate_stream_read(_stream) \
    __validate_not_null(_stream); \
    if (!stream_can_read(_stream)) { \
        return error(CODE_ACCESS_DENIED, "stream does not support read"); \
    }

#define __validate_stream_write(_stream) \
    __validate_not_null(_stream); \
    if (!stream_can_write(_stream)) { \
        return error(CODE_ACCESS_DENIED, "stream does not support write"); \
    }

#define __validate_stream_seek(_stream, _channel) \
    __validate_not_null(_stream); \
    if (!stream_can_seek(_stream, _channel)) { \
        return error(CODE_ACCESS_DENIED, "stream does not support seek"); \
    }

#define __validate_stream_flush(_stream) \
    __validate_not_null(_stream); \
    if (!stream_can_flush(_stream)) { \
        return error(CODE_ACCESS_DENIED, "stream does not support flush"); \
    }

#define __validate_stream_erase(_stream) \
    __validate_not_null(_stream); \
    if (!stream_can_erase(_stream)) { \
        return error(CODE_ACCESS_DENIED, "stream does not support erase"); \
    }

code_t stream_claim(stream_t *self, void *owner) {
    validate_not_null(self, owner);

    if (self->owner != NULL) {
        return error(CODE_ACCESS_DENIED, "stream_claim: stream already claimed by another owner: %x", self->owner);
    }

    self->owner = owner;
    return CODE_SUCCESS;
}

code_t stream_release(stream_t *self, void *owner) {
    validate_not_null(self, owner);

    if (self->owner == NULL) {
        return error(CODE_ACCESS_DENIED, "stream_release: stream not currently claimed");
    }

    if (self->owner != owner) {
        return error(CODE_ACCESS_DENIED, "stream_release: stream not claimed by this owner: %x != %x", owner, self->owner);
    }

    self->owner = NULL;
    return CODE_SUCCESS;
}

#if OS_CAPS(CORE_EVENTS)
code_t stream_auto_detect_caps(stream_t *self, bool update_caps, bool update_supported_events) {
#else
code_t stream_auto_detect_caps(stream_t *self, bool update_caps) {
#endif
    validate_not_null(self);

    if (update_caps) {
        clear_flags(self->cfg.caps, STREAM_CAPS_READ | STREAM_CAPS_WRITE | STREAM_CAPS_SEEK | STREAM_CAPS_FLUSH);
    }

#if OS_CAPS(CORE_EVENTS)
    // TODO: try_fail where applicable
    if (update_supported_events && self->events.supported_events.count > 0) {
        arraylist_clear(&self->events.supported_events, false);
    }
    
    if (self->can_read != NULL && self->can_read(self)) {
        if (update_caps) {
            set_flags(self->cfg.caps, STREAM_CAPS_READ, true);
        }
        if (update_supported_events) {
            event_manager_add_supported_event(&self->events, &STREAM_EVENT_READ);
            if (self->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE) {
                event_manager_add_supported_event(&self->events, &STREAM_EVENT_RX);
            } else {
                event_manager_add_supported_event(&self->events, &STREAM_EVENT_TX);
            }
        }
    }
    if (self->can_write != NULL && self->can_write(self)) {
        if (update_caps) {
            set_flags(self->cfg.caps, STREAM_CAPS_WRITE, true);
        }
        if (update_supported_events) {
            event_manager_add_supported_event(&self->events, &STREAM_EVENT_WRITE);
            if (self->cfg.polarity == STREAM_POLARITY_RX_READ_TX_WRITE) {
                event_manager_add_supported_event(&self->events, &STREAM_EVENT_TX);
            } else {
                event_manager_add_supported_event(&self->events, &STREAM_EVENT_RX);
            }
        }
    }
    if (self->can_seek != NULL && self->can_seek(self, STREAM_CHANNEL_ANY)) {
        if (update_caps) {
            set_flags(self->cfg.caps, STREAM_CAPS_SEEK, true);
        }
        if (update_supported_events) {
            event_manager_add_supported_event(&self->events, &STREAM_EVENT_SEEK);
        }
    }
    if (self->can_flush != NULL && self->can_flush(self)) {
        if (update_caps) {
            set_flags(self->cfg.caps, STREAM_CAPS_FLUSH, true);
        }
        if (update_supported_events) {
            event_manager_add_supported_event(&self->events, &STREAM_EVENT_END_OF_STREAM);
        }
    }

    if (update_supported_events) {
        event_manager_add_supported_event(&self->events, &STREAM_EVENT_ERROR);
    }
#endif

    if (update_caps) {
        set_flags(self->cfg.caps, STREAM_CAPS_DISPOSE, true);
    }

    return CODE_SUCCESS;
}

/// @brief Overridable function to write_byte a sequence of bytes to a stream
/// @return Number of bytes written, or negative error code
WEAK code_t stream_write(stream_t *stream, void *pdata, len_t size) {
    validate_not_null(stream);

    if (pdata == NULL || size <= 0) {
        return CODE_NO_DATA;
    }
    if (stream->write != NULL) {
        return stream->write(stream, pdata, size);
    } else {
        code_t ret = 0;
        int written = 0;
        for (unsigned int i = 0; i < size; i++) {
            ret = stream->write_byte(stream, pdata + i);
            if (ret != CODE_SUCCESS) {
                return ret;
            } else {
                written += ret;
            }
        }
        return ret;
    }
}

WEAK vlen_t stream_remaining(stream_t *stream, stream_channel_t channel) {
    __validate_stream_seek(stream, channel);

    if (stream_can_seek(stream, channel)) {
        return stream->get_len(stream, channel) - stream->get_pos(stream, channel);
    } else {
        return CODE_UNSUPPORTED;
    }
}

WEAK code_t stream_write_char(stream_t *stream, char c) {
    validate_not_null(stream);

    if (stream->write_byte != NULL) {
        return stream->write_byte(stream, &c);
    } else {
        return stream_write(stream, &c, 1);
    }
}

WEAK code_t stream_write_byte(stream_t *stream, byte_t b) {
    validate_not_null(stream);

    if (stream->write_byte != NULL) {
        return stream->write_byte(stream, &b);
    } else {
        return stream_write(stream, &b, 1);
    }
}

// TODO: should these return something more useful like the number of bytes written?
// can't really return a pointer to the stream because it's not guaranteed to be a buffered stream
WEAK code_t stream_write_str(stream_t *stream, const char *str, bool terminate) {
    return stream_write_strln(stream, str, -1, -1, terminate);
}

WEAK code_t stream_write_strl(stream_t *stream, const char *str, len_t str_len, bool terminate) {
    return stream_write_strln(stream, str, str_len, -1, terminate);
}

WEAK code_t stream_write_strn(stream_t *stream, const char *str, int max_len, bool terminate) {
    return stream_write_strln(stream, str, -1, max_len, terminate);
}

WEAK code_t stream_write_strln(stream_t *stream, const char *str, int str_len, int max_len, bool terminate) {
    validate_not_null(stream);

    if (str == NULL) {
        return CODE_NO_DATA;
    }

    code_t result = CODE_SUCCESS;

    const char *p = str;
    while (*p != '\0') {
        // if str_len was passed in >= 0, then we should stop writing after max_len bytes
        // and return normally
        if (str_len > 0 && (p - str) >= str_len) {
            break;
        }
        // if max_len was passed in >= 0, then we should stop writing after max_len bytes
        // and return CODE_OVERFLOW
        if (max_len >= 0 && max_len-- <= 0) {
            result = CODE_OVERFLOW;
            break;
        }
        if (!stream->can_write(stream)) {
            result = CODE_STREAM_NOT_WRITABLE;
            break;
        }
        result = stream->write_byte(stream, (void*)p++);
        if (!SUCCESS) {
            break;
        }
    }

    if (terminate) {
        if (!stream->can_write(stream)) {
            result = CODE_STREAM_NOT_WRITABLE;
        } else {
            result = stream->write_byte(stream, (void*)"\0");
        }
    }
    
    return result;
}

code_t stream_set_pos(stream_t *stream, stream_channel_t channel, len_t pos) {
    validate_not_null(stream);

    if (stream->can_seek(stream, channel)) {
        if (channel == STREAM_CHANNEL_NONE) {
            return CODE_NO_CHANGE;
        }
        if (stream->set_pos != NULL) {
            return stream->set_pos(stream, channel, pos);
        } else if (stream->seek != NULL) {
            return stream->seek(stream, channel, pos, NULL);
        } else {
            return CODE_UNSUPPORTED;
        }
    } else {
        return CODE_UNSUPPORTED;
    }
}

code_t stream_close(stream_t *stream) {
    validate_not_null(stream);
    if (stream->close == NULL) {
        return CODE_UNSUPPORTED;
    }
    return stream->close(stream);
}

bool stream_is_ended(stream_t *stream) {
    return stream != NULL && stream->state == STREAM_STATE_ENDED;
}

WEAK code_t stream_dispose(stream_t *stream) {
    validate_not_null(stream);

    if (stream->owner != NULL) {
        return error(CODE_ACCESS_DENIED, "stream_dispose: stream is owned by another object: %x and must be released first", stream->owner);
    }
    
    if (stream->dispose != NULL) {
        return stream->dispose(stream);
    } else {
        stream->state = STREAM_STATE_UNINITIALIZED;
    }
    return CODE_SUCCESS;
}

code_t stream_write_strf(stream_t *stream, bool terminate, const char *str, ...) {
    va_list valist;
    va_start(valist, str);
    code_t result = stream_write_strv(stream, terminate, str, valist);
    va_end(valist);
    return result;
}

code_t stream_write_strv(stream_t *stream, bool terminate, const char *str, va_list valist) {
    // npf_cnt_putc_ctx_t pc_cnt;
    // npf_begin_stream(&pc_cnt, 
    int written = npf_vstreamf(stream, terminate, str, valist);

    return CODE_SUCCESS;
}

/// @brief Overridable function to read_byte a single byte from a stream
/// @return Number of bytes read, or negative error code
WEAK vlen_t stream_read(stream_t *stream, void *pdata, len_t size) {
    __validate_stream_read(stream);
    if (stream->read != NULL) {
        return stream->read(stream, pdata, size);
    } else if (stream->read_byte != NULL) {
        code_t result = CODE_SUCCESS;
        len_t read = 0;
        for (len_t i = 0; i < size; i++) {
            result = stream->read_byte(stream, pdata + i);
            if (result == CODE_SUCCESS) {
                read++;
            } else {
                break;
            }
        }
        return read;
    } else {
        return error(CODE_UNSUPPORTED, "stream_read: stream does not implement any read function");
    }
}

code_t stream_fill_chunk_at(stream_t *stream, char c, len_t pos, len_t size) {
    validate_not_null(stream);

    code_t result = CODE_SUCCESS;
    if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        stream->set_pos(stream, STREAM_CHANNEL_WRITE, pos);
        len_t remaining = size;
        len_t len;
        // TODO: write this in chunks?
        char buf[32];
        memset(&buf, c, sizeof(buf));

        while (remaining > 0) {
            len = min32(remaining, sizeof(buf));
            result = stream->write(stream, buf, len);

            if (!IS_SUCCESS(result)) {
                break;
            }

            remaining -= len;
        }
    } else if (stream->can_write(stream)) {
        while (stream->can_write(stream)) {
            result = stream->write_byte(stream, &c);
            if (result != CODE_SUCCESS) {
                break;
            }
        }
    } else {
        result = CODE_UNSUPPORTED;
    }
    
    return result;
}

code_t stream_fill_chunk(stream_t *stream, char c, len_t size) {
    validate_not_null(stream);

    if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        return stream_fill_chunk_at(stream, c, stream->get_pos(stream, STREAM_CHANNEL_WRITE), size);
    } else {
        return CODE_UNSUPPORTED;
    }
}

code_t stream_fill(stream_t *stream, char c) {
    validate_not_null(stream);

    if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        return stream_fill_chunk_at(stream, c, 0, stream->get_len(stream, STREAM_CHANNEL_WRITE));
    } else {
        return CODE_UNSUPPORTED;
    }
}

code_t stream_fill_from(stream_t *stream, char c, len_t pos) {
    validate_not_null(stream);

    if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        len_t size = stream->get_len(stream, STREAM_CHANNEL_WRITE);
        if (pos >= size) {
            return error(CODE_INDEX_OUT_OF_RANGE, "stream_fill_from: pos %i is greater than size %i", pos, size);
        }
        return stream_fill_chunk_at(stream, c, pos, size - pos);
    } else {
        return CODE_UNSUPPORTED;
    }
}

WEAK vlen_t stream_read_to_end(stream_t *stream, ibuf_t *dest) {
    validate_not_null(stream, dest);
    __validate_stream_read(stream);

    // TODO: pretty inefficient, read one byte at a time and constantly alloc...
    // should be improved if used
    if (stream->read_to_end != NULL) {
        // use read_to_end implementation as first choice if available
        return stream->read_to_end(stream, dest);
    } else if (stream->read != NULL) {
        // TODO: test this
        byte_t buf[32];
        len_t read = 0;
        len_t total = 0;
        while (stream_can_read(stream)) {
            read = stream->read(stream, buf, sizeof(buf));
            if (read > 0) {
                MEMCPY(dest->buf + total, buf, read);
                total += read;
            } else {
                break;
            }
        }
        return total;
    } else if (stream->read_byte != NULL) {
        void *data = dest->buf;
        len_t size = 0;
        bool reallocd = false;
        code_t ret = CODE_SUCCESS;
        while (stream_can_read(stream)) {
            void *new_data = REALLOC(data, size + 1);
            if (new_data == NULL) {
                if (reallocd) {
                    FREE(data);
                }
                return 0;
            }
            data = new_data;
            ret = stream->read_byte(stream, data + size);
            if (ret != CODE_SUCCESS) {
                if (reallocd) {
                    FREE(data);
                }
                return 0;
            }
            size++;
        }
        byte_t *new_data = REALLOC(data, size + 1);
        if (new_data == NULL) {
            if (reallocd) {
                FREE(data);
            }
            return 0;
        }
        data = new_data;
        // TODO: maybe shouldn't assume we want to null terminate?
        // data[size] = '\0';
        return size;
    } else {
        error(CODE_UNSUPPORTED, "stream_read_to_end: stream does not implement any read functions");
        return 0;
    }
}

vlen_t stream_copy(stream_t *src, stream_t *dest, len_t src_offset, len_t dest_offset, len_t size) {
    __validate_stream_read(src);
    __validate_stream_write(dest);
    if (size == 0) {
        return 0;
    }

    if (src_offset > 0) {
        // if the stream cannot seek, we cannot adjust the read position, so we rely on the caller to provide the correct offset
        if (stream_can_seek(src, STREAM_CHANNEL_READ)) {
            vlen_t src_size = stream_get_size(src, STREAM_CHANNEL_READ);
            if (IS_FAILURE(src_size)) {
                return error(src_size, "stream_copy: failed to get source stream size");
            } else if (src_offset + size > src_size) {
                if (src->cfg.read_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
                    return error(CODE_TRUNCATED, "stream_copy: source stream too small for requested size: %d", size);
                }
            }

            try_fail(stream_set_pos(src, STREAM_CHANNEL_READ, src_offset));
        } else {
            return error(CODE_UNSUPPORTED, "stream_copy: source stream cannot seek to the requested offset");
        }
    }

    if (dest_offset > 0) {
        // if the stream cannot seek, we cannot adjust the read position, so we rely on the caller to provide the correct offset
        if (stream_can_seek(dest, STREAM_CHANNEL_WRITE)) {
            vlen_t dest_size = stream_get_size(dest, STREAM_CHANNEL_WRITE);
            if (IS_FAILURE(dest_size)) {
                return error(dest_size, "stream_copy: failed to get destination stream size");
            } else if (dest_offset + size > dest_size) {
                if (dest->cfg.write_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
                    return error(CODE_TRUNCATED, "stream_copy: destination stream too small for requested size: %d", size);
                }
            }

            try_fail(stream_set_pos(dest, STREAM_CHANNEL_WRITE, dest_offset));
        } else {
            return error(CODE_UNSUPPORTED, "stream_copy: destination stream cannot seek to the requested offset");
        }
    }

    // TODO: buf size configurable?
    byte_t buf[STREAM_TRANSFER_BUF_SIZE];
    len_t remain = size;
    len_t total_read = 0;
    len_t total_written = 0;

#if OS_CAPS(CORE_EVENTS)
    event_manager_set_enabled(&src->events, false);
    event_manager_set_enabled(&dest->events, false);
#endif

    while (remain > 0) {
        size_t read_size = minu32(remain, STREAM_TRANSFER_BUF_SIZE);
        src->state = STREAM_STATE_READING;
        len_t read = src->read(src, buf, read_size);
        src->state = STREAM_STATE_IDLE;
        total_read += read;
        if (read < 0) {
            return error(read, "stream_copy: failed to read from source stream");
        } else if (read < read_size) {
            break;
        }

        dest->state = STREAM_STATE_WRITING;
        len_t written = dest->write(dest, buf, read);
        dest->state = STREAM_STATE_IDLE;
        total_written += written;
        remain -= written;

        if (written < read) {
            break;
        }
    }

#if OS_CAPS(CORE_EVENTS)
    event_manager_set_enabled(&src->events, true);
    event_manager_set_enabled(&dest->events, true);
#endif

    if (remain > 0 && (src->cfg.read_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING || dest->cfg.write_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING)) {
        return error(CODE_TRUNCATED, "stream_copy: transfer stalled with %d bytes remaining", remain);
    }

#if OS_CAPS(CORE_EVENTS)
    if (total_read > 0) {
        event_manager_emit(&src->events, &STREAM_EVENT_READ, src, &total_read);
    }
    if (total_written > 0) {
        event_manager_emit(&dest->events, &STREAM_EVENT_WRITE, dest, &total_written);
    }
#endif

    if (remain > 0) {
        return CODE_PARTIAL_SUCCESS;
    } else {
        return CODE_SUCCESS;
    }
}

vlen_t stream_copy_all(stream_t *src, stream_t *dest) {
    validate_not_null(src, dest);
    __validate_stream_read(src);
    __validate_stream_write(dest);

    code_t result = CODE_SUCCESS;
    len_t transferred = 0;
    byte_t buf[STREAM_TRANSFER_BUF_SIZE];

    src->state = STREAM_STATE_READING;
    dest->state = STREAM_STATE_WRITING;

#if OS_CAPS(CORE_EVENTS)
    // suppress events while transferring so we don't spam the event queue, we'll emit them after
    event_manager_set_enabled(&src->events, false);
    event_manager_set_enabled(&dest->events, false);
#endif
    
    len_t read = 0;
    len_t written = 0;
    while (src->can_read(src)) {
        read = src->read(src, buf, STREAM_TRANSFER_BUF_SIZE);
        if (read > 0) {
            written = dest->write(dest, buf, read);
            if (written < read) {
                result = error(CODE_TRUNCATED, "stream_copy_all: wrote %d bytes, expected %d", written, read);
                break;
            }
            transferred += written;
        } else {
            break;
        }
    }

    src->state = STREAM_STATE_IDLE;
    dest->state = STREAM_STATE_IDLE;

#if OS_CAPS(CORE_EVENTS)
    event_manager_set_enabled(&src->events, true);
    event_manager_set_enabled(&dest->events, true);

    event_manager_emit(&src->events, &STREAM_EVENT_READ, src, &transferred);
    event_manager_emit(&dest->events, &STREAM_EVENT_WRITE, dest, &transferred);
#endif

    return transferred;
}

vlen_t stream_get_size(stream_t *stream, stream_channel_t channel) {
    validate_not_null(stream);

    if (channel == STREAM_CHANNEL_INPUT) {
        if (!has_flags(stream->cfg.caps, STREAM_CAPS_READ | STREAM_CAPS_SEEK)) {
            return CODE_UNSUPPORTED;
        } else if (stream->get_size == NULL) {
            return CODE_UNIMPLEMENTED;
        } else {
            return stream->get_size(stream, channel);
        }
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        if (!has_flags(stream->cfg.caps, STREAM_CAPS_WRITE | STREAM_CAPS_SEEK)) {
            return CODE_UNSUPPORTED;
        } else if (stream->get_size == NULL) {
            return CODE_UNIMPLEMENTED;
        } else {
            return stream->get_size(stream, channel);
        }
    }
}

code_t stream_erase(stream_t *stream, len_t pos, len_t size) {
    validate_not_null(stream);

    if (size == 0) {
        return CODE_NO_CHANGE;
    }

    if (!has_flags(stream->cfg.caps, STREAM_CAPS_ERASE)) {
        return CODE_UNSUPPORTED;
    } else if (stream->erase == NULL) {
        return CODE_UNIMPLEMENTED;
    } else {
        return stream->erase(stream, pos, size);
    }
}

code_t stream_clear(stream_t *stream) {
    validate_not_null(stream);

    vlen_t result = stream_get_size(stream, STREAM_CHANNEL_OUTPUT);

    if (result < 0) {
        return result;
    } 
    return stream_erase(stream, 0, result);
}



