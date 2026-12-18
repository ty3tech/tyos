#include "t3/core/pipe.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"


// A pipe, see pipe.h.

static void __pipe_update_state(pipe_stream_t *self) {
    if (self->write_closed && self->count == 0) {
        self->stream.state = STREAM_STATE_ENDED;
    } else {
        self->stream.state = STREAM_STATE_IDLE;
    }
}

static vlen_t __pipe_read(stream_t *stream, void *pdata, len_t size) {
    pipe_stream_t *self = (pipe_stream_t *)stream;
    byte_t *dest = pdata;

    len_t n = size < self->count ? size : self->count;
    for (len_t i = 0; i < n; i++) {
        dest[i] = self->buf[self->head];
        self->head = (self->head + 1) % self->size;
    }
    self->count -= n;
    __pipe_update_state(self);
    return n;
}

static code_t __pipe_read_byte(stream_t *stream, void *b) {
    // CODE_NO_DATA is not a failure: nothing there right now, or ended
    return __pipe_read(stream, b, 1) == 1 ? CODE_SUCCESS : CODE_NO_DATA;
}

static code_t __pipe_write(stream_t *stream, void *pdata, len_t size) {
    pipe_stream_t *self = (pipe_stream_t *)stream;
    byte_t *src = pdata;

    if (self->write_closed || self->read_closed) {
        return CODE_STREAM_NOT_WRITABLE;
    }
    if (size > self->size) {
        return error(CODE_OVERFLOW, "pipe: a write of %u bytes can never fit in a pipe of %u", size, self->size);
    }
    if (size > self->size - self->count) {
        // all or nothing, so that what one writer sends in one call stays together
        self->refused += size;
        return CODE_INSUFFICIENT_SPACE;
    }

    len_t tail = (self->head + self->count) % self->size;
    for (len_t i = 0; i < size; i++) {
        self->buf[tail] = src[i];
        tail = (tail + 1) % self->size;
    }
    self->count += size;
    __pipe_update_state(self);
    return CODE_SUCCESS;
}

static code_t __pipe_write_byte(stream_t *stream, void *b) {
    return __pipe_write(stream, b, 1);
}

static bool __pipe_can_read(stream_t *stream) {
    return ((pipe_stream_t *)stream)->count > 0;
}

static bool __pipe_can_write(stream_t *stream) {
    pipe_stream_t *self = (pipe_stream_t *)stream;
    return !self->write_closed && !self->read_closed && self->count < self->size;
}

static bool __pipe_can_not(stream_t *stream) {
    return false;
}

static bool __pipe_can_seek(stream_t *stream, stream_channel_t channel) {
    return false;
}

// bytes waiting to be read
static vlen_t __pipe_get_len(stream_t *stream, stream_channel_t channel) {
    return ((pipe_stream_t *)stream)->count;
}

static vlen_t __pipe_get_size(stream_t *stream, stream_channel_t channel) {
    return ((pipe_stream_t *)stream)->size;
}

static code_t __pipe_close(stream_t *stream) {
    pipe_stream_t *self = (pipe_stream_t *)stream;
    self->write_closed = true;
    __pipe_update_state(self);
    return CODE_SUCCESS;
}

code_t pipe_stream_init(pipe_stream_t *self, void *buf, len_t size) {
    validate_not_null(self);
    validate(size > 0);

    stream_config_t cfg = STREAM_CONFIG();
    cfg.stream_type = STREAM_TYPE_OTHER;
    cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    cfg.read_behavior = STREAM_BEHAVIOR_AVAILABLE;
    cfg.write_behavior = STREAM_BEHAVIOR_ALL_OR_NOTHING;
    try_fail(stream_init(&self->stream, &cfg));

    self->owns_buf = (buf == NULL);
    self->buf = buf != NULL ? buf : MALLOC(size);
    if (self->buf == NULL) {
        return error(CODE_ALLOC_FAIL, "pipe_stream_init: failed to allocate %u bytes", size);
    }
    self->size = size;

    self->stream.impl = self;
    self->stream.read = __pipe_read;
    self->stream.read_byte = __pipe_read_byte;
    self->stream.write = __pipe_write;
    self->stream.write_byte = __pipe_write_byte;
    self->stream.can_read = __pipe_can_read;
    self->stream.can_write = __pipe_can_write;
    self->stream.can_seek = __pipe_can_seek;
    self->stream.can_flush = __pipe_can_not;
    self->stream.can_erase = __pipe_can_not;
    self->stream.get_len = __pipe_get_len;
    self->stream.get_size = __pipe_get_size;
    self->stream.close = __pipe_close;

    pipe_stream_reset(self);
    return CODE_SUCCESS;
}

void pipe_stream_reset(pipe_stream_t *self) {
    self->head = 0;
    self->count = 0;
    self->write_closed = false;
    self->read_closed = false;
    self->refused = 0;
    self->stream.state = STREAM_STATE_IDLE;
}

void pipe_stream_close_read(pipe_stream_t *self) {
    self->read_closed = true;
    self->head = 0;
    self->count = 0;
    __pipe_update_state(self);
}

void pipe_stream_dispose(pipe_stream_t *self) {
    if (self == NULL) {
        return;
    }
    if (self->owns_buf && self->buf != NULL) {
        FREE(self->buf);
    }
    self->buf = NULL;
    self->size = 0;
    self->count = 0;
    self->stream.state = STREAM_STATE_DISPOSED;
}
