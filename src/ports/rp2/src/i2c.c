#include "t3/rp2/core.h"
#include "hardware/i2c.h"
#include "t3/hal/i2c.h"
#include "t3/time.h"
#include "t3/bin.h"

#define I2C_RW_BUF_SIZE 64

static byte_t __buf0[I2C_RW_BUF_SIZE];
static byte_t __buf1[I2C_RW_BUF_SIZE];
static ring_buffer_t __rbuf0;
static ring_buffer_t __rbuf1;
#define I2C_GET_INST(num) (num == 0 ? i2c0 : i2c1)
#define I2C_GET_RBUF(num) (num == 0 ? __rbuf0 : __rbuf1)


static code_t __i2c_stream_write(stream_t *stream, void *pdata, len_t size) {
    i2c_t *self = stream->impl;
    i2c_inst_t *impl = self->impl;
    size_t avail = i2c_get_write_available(impl);

    if (size == 0) { // size of 0 indicates read available
        return CODE_INVALID_ARGS;
    }

    int read = 0;

    if (avail < size) {
        if (stream->cfg.write_behavior == STREAM_BEHAVIOR_AVAILABLE) {
            return __i2c_stream_write(stream, pdata, avail);
        } else if (stream->cfg.write_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
            return CODE_INSUFFICIENT_SPACE;
        }
    }

    if (stream->cfg.write_behavior == STREAM_BEHAVIOR_BLOCK_TIMEOUT && stream->cfg.timeout > 0) {
        read = i2c_write_timeout_us(impl, self->dev->addr, pdata, size, false, stream->cfg.timeout); // ticks is microseconds on the rp2040
    } else {
        read = i2c_write_blocking(impl, self->dev->addr, pdata, size, false);
    }

    if (read == PICO_ERROR_GENERIC) {
        return error(CODE_PORT_ERROR, "i2c write error in pico sdk");
    } else {
        return CODE_SUCCESS;
    }
}

static code_t __i2c_stream_write_byte(stream_t *stream, byte_t *out_b) {
    i2c_t *self = stream->impl;
    i2c_inst_t *impl = self->impl;
    size_t avail = i2c_get_write_available(impl);
    
    if (avail < 1) {
        if (stream->cfg.write_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
            return CODE_INSUFFICIENT_DATA;
        } else if (stream->cfg.write_behavior == STREAM_BEHAVIOR_AVAILABLE) {
            return CODE_TRUNCATED;
        } else {
            // i2c_read_byte_raw is not blocking and asserts on empty queue, so if configured to
            // wait or timeout we need to use read instead
            return __i2c_stream_write(stream, out_b, 1);
        }
    }

    i2c_write_byte_raw(impl, *out_b);
    return CODE_SUCCESS;
}


static code_t __i2c_stream_read(stream_t *stream, void *out_buf, len_t size) {
    i2c_t *self = stream->impl;
    i2c_inst_t *impl = self->impl;
    size_t avail = i2c_get_read_available(impl);

    if (size == 0) { // size of 0 indicates read available
        if (avail > 0) {
            return __i2c_stream_read(stream, out_buf, avail);
        } else {
            return CODE_NO_DATA;
        }
    }

    int read = 0;

    if (avail < size) {
        if (stream->cfg.read_behavior == STREAM_BEHAVIOR_AVAILABLE) {
            return __i2c_stream_read(stream, out_buf, avail);
        } else if (stream->cfg.read_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
            return CODE_INSUFFICIENT_DATA;
        }
    }

    if (stream->cfg.read_behavior == STREAM_BEHAVIOR_BLOCK_TIMEOUT && stream->cfg.timeout > 0) {
        read = i2c_read_timeout_us(impl, self->dev->addr, out_buf, size, false, stream->cfg.timeout); // ticks is microseconds on the rp2040
    } else {
        read = i2c_read_blocking(impl, self->dev->addr, out_buf, size, false);
    }

    if (read == PICO_ERROR_GENERIC) {
        return error(CODE_PORT_ERROR, "i2c read error in pico sdk");
    } else {
        return CODE_SUCCESS;
    }
}

static code_t __i2c_stream_read_byte(stream_t *stream, byte_t *out_b) {
    i2c_t *self = stream->impl;
    i2c_inst_t *impl = self->impl;
    size_t avail = i2c_get_read_available(impl);
    
    if (avail < 1) {
        if (stream->cfg.read_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
            return CODE_INSUFFICIENT_DATA;
        } else if (stream->cfg.read_behavior == STREAM_BEHAVIOR_AVAILABLE) {
            return CODE_TRUNCATED;
        } else {
            // i2c_read_byte_raw is not blocking and asserts on empty queue, so if configured to
            // wait or timeout we need to use read instead
            return __i2c_stream_read(stream, out_b, 1);
        }
    }
    
    *out_b = i2c_read_byte_raw(impl);
    return CODE_SUCCESS;
}

static len_t __i2c_stream_read_to_end(stream_t *stream, bytes_t *dest) {
    return __i2c_stream_read(stream, dest, 0);
}

static bool __i2c_stream_can_read(stream_t *stream) {
    i2c_t *self = stream->impl;
    i2c_inst_t *impl = self->impl;
    return i2c_get_read_available(impl) > 0;
}

static bool __i2c_stream_can_write(stream_t *stream) {
    i2c_t *self = stream->impl;
    i2c_inst_t *impl = self->impl;
    return i2c_get_write_available(impl) > 0;
}


void i2c_init_inst(i2c_t *self, inst_num_t inst_num, baudrate_t baudrate) {
    i2c_inst_t *impl = I2C_GET_INST(inst_num);
    i2c_init(impl, baudrate);
    self->impl = impl;
    self->baudrate = baudrate;
    self->inst_num = inst_num;

    stream_init(&self->stream);
    self->stream.impl = self;
    self->stream.read = __i2c_stream_read;
    self->stream.read_byte = __i2c_stream_read_byte;
    self->stream.read_to_end = __i2c_stream_read_to_end;
    self->stream.write = __i2c_stream_write;
    self->stream.write_byte = __i2c_stream_write_byte;
    self->stream.can_read = __i2c_stream_can_read;
    self->stream.can_write = __i2c_stream_can_write;
    self->stream.can_seek = stream_caps_false;
    self->stream.state = STREAM_STATE_INITIALIZED;
}