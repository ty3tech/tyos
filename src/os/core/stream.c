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
        if (stream->cfg.auto_expand) {
            bufputc_ctx->len = SIZE_MAX;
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
    self->owner = cfg->owner;
    self->input = NULL;
    self->output = NULL;
    self->begin_op = __stream_begin_op;
    self->end_op = __stream_end_op;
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
    validate_not_null(stream);

    if (stream->can_seek(stream, channel)) {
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
WEAK len_t stream_read(stream_t *stream, void *pdata, len_t size) {
    if (stream == NULL) {
        return CODE_NULL_REF;
    }
    if (stream->read != NULL) {
        return stream->read(stream, pdata, size);
    } else {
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


WEAK len_t stream_read_to_end(stream_t *stream, ibuf_t *dest) {
    validate_not_null(stream);

    // TODO: pretty inefficient, read one byte at a time and constantly alloc...
    // should be improved if used
    if (!stream->can_read(stream)) {
        error(CODE_UNSUPPORTED, "stream_read_to_end: stream cannot read");
        return 0;
    }

    if (stream->read_to_end != NULL) {
        return stream->read_to_end(stream, dest);
    } else if (stream->read_byte != NULL) {
        void *data = dest->buf;
        len_t size = 0;
        bool reallocd = false;
        code_t ret = CODE_SUCCESS;
        while (stream->can_read(stream)) {
            void *new_data = mem->realloc(data, size + 1);
            if (new_data == NULL) {
                if (reallocd) {
                    mem->free(data);
                }
                return 0;
            }
            data = new_data;
            ret = stream->read_byte(stream, data + size);
            if (ret != CODE_SUCCESS) {
                if (reallocd) {
                    mem->free(data);
                }
                return 0;
            }
            size++;
        }
        byte_t *new_data = mem->realloc(data, size + 1);
        if (new_data == NULL) {
            if (reallocd) {
                mem->free(data);
            }
            return 0;
        }
        data = new_data;
        // TODO: maybe shouldn't assume we want to null terminate?
        // data[size] = '\0';
        return size;
    } else if (stream->read != NULL) {
        // TODO: test this
        byte_t buf[32];
        len_t read = 0;
        len_t total = 0;
        while (stream->can_read(stream)) {
            read = stream->read(stream, buf, sizeof(buf));
            if (read > 0) {
                memcpy(dest->buf + total, buf, read);
                total += read;
            } else {
                break;
            }
        }
        return total;
    } else {
        error(CODE_UNSUPPORTED, "stream_read_to_end: stream does not implement any read functions");
        return 0;
    }
}

code_t stream_transfer(stream_t *src, stream_t *dest, len_t size, len_t *ptransferred) {
    validate_not_null(src, dest);

    code_t result = CODE_SUCCESS;
    byte_t buf[size];
    if (!src->can_read(src)) {
        return CODE_STREAM_NOT_READABLE;
    }
    if (!dest->can_write(dest)) {
        return CODE_STREAM_NOT_WRITABLE;
    }

    src->state = STREAM_STATE_READING;
    len_t read = src->read(src, buf, size);
    src->state = STREAM_STATE_IDLE;

    len_t written = 0;

    if (read > 0) {
#if OS_CAPS(CORE_EVENTS)
        event_manager_emit(&src->events, &STREAM_EVENT_READ, src, &read);
#endif
        
        dest->state = STREAM_STATE_WRITING;
        written = dest->write(dest, buf, read);
        dest->state = STREAM_STATE_IDLE;

#if OS_CAPS(CORE_EVENTS)
        if (written > 0) {
            event_manager_emit(&dest->events, &STREAM_EVENT_WRITE, dest, &written);
        }
    }
#endif

    if (ptransferred != NULL) {
        *ptransferred = written;
    }

    if (read < size) {
        result = error(CODE_TRUNCATED, "stream_transfer: read %d bytes, expected %d", read, size);
    }
    if (written < read) {
        result = error(CODE_TRUNCATED, "stream_transfer: wrote %d bytes, expected %d", written, read);
    }
    
    return result;
}

code_t stream_transfer_all(stream_t *src, stream_t *dest, len_t *ptransferred) {
    validate_not_null(src, dest);

    code_t result = CODE_SUCCESS;
    len_t transferred = 0;
    byte_t buf[STREAM_TRANSFER_BUF_SIZE];
    if (!src->can_read(src)) {
        return CODE_STREAM_NOT_READABLE;
    }
    if (!dest->can_write(dest)) {
        return CODE_STREAM_NOT_WRITABLE;
    }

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
                result = error(CODE_TRUNCATED, "stream_transfer_all: wrote %d bytes, expected %d", written, read);
                break;
            }
            transferred += written;
        } else {
            break;
        }
    }

    src->state = STREAM_STATE_IDLE;
    dest->state = STREAM_STATE_IDLE;

    if (ptransferred != NULL) {
        *ptransferred = transferred;
    }

#if OS_CAPS(CORE_EVENTS)
    event_manager_set_enabled(&src->events, true);
    event_manager_set_enabled(&dest->events, true);

    event_manager_emit(&src->events, &STREAM_EVENT_READ, src, &transferred);
    event_manager_emit(&dest->events, &STREAM_EVENT_WRITE, dest, &transferred);
#endif

    return result;
}



