#include "t3/rp2/core.h"
#include "t3/io/board.h"
#include "t3/io/i2c.h"
#include "t3/hal/i2c.h"
#include "t3/core/time.h"
#include "t3/core/bin.h"


#if HAL_CAPS(I2C)

#include "hardware/i2c.h"


#define I2C_RW_BUF_SIZE 128

static byte_t __buf0[I2C_RW_BUF_SIZE];
static byte_t __buf1[I2C_RW_BUF_SIZE];
static ring_buffer_t __rbuf0;
static ring_buffer_t __rbuf1;

#define I2C_GET_INST(num) (num == 0 ? i2c0 : i2c1)
#define I2C_GET_RBUF(num) (num == 0 ? __rbuf0 : __rbuf1)

#define I2C_GET_DEF_SCL(n) \
(n == 0 ? 3 : \
(n == 1 ? 7 : -1))

#define I2C_GET_DEF_SDA(n) \
(n == 0 ? 4 : \
(n == 1 ? 6 : -1))


// TODO: I2C IRQ handing

static code_t __i2c_stream_write(stream_t *stream, void *pdata, len_t size) {
    i2c_dev_t *dev = stream->impl;
    i2c_t *i2c = dev->i2c;
    i2c_inst_t *impl = i2c->impl;
    assert(i2c->status == I2C_STATUS_ACTIVATED);

    size_t avail = i2c_get_write_available(impl);

    if (size == 0) { // size of 0 indicates read available
        return CODE_INVALID_ARGS;
    }

    int read = 0;

    if (avail < size) {
        if (stream->cfg.write_behavior == STREAM_BEHAVIOR_AVAILABLE) {
            return __i2c_stream_write(stream, pdata, avail);
        } else if (stream->cfg.write_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
            return error(CODE_INSUFFICIENT_SPACE, "__i2c_stream_write: insufficient space available to write %d bytes and behavior set to STREAM_BEHAVIOR_ALL_OR_NOTHING", size);
        }
    }

    bool nostop = has_flags(dev->flags, I2C_DEV_FLAG_NOSTOP);

    if (stream->cfg.write_behavior == STREAM_BEHAVIOR_BLOCK_TIMEOUT && stream->cfg.timeout > 0) {
        read = i2c_write_timeout_us(impl, dev->addr, pdata, size, nostop, stream->cfg.timeout); // ticks is microseconds on the rp2040
    } else {
        read = i2c_write_blocking(impl, dev->addr, pdata, size, nostop);
    }

    if (read == PICO_ERROR_GENERIC) {
        return error(CODE_PORT_ERROR, "i2c write error in pico sdk");
    } else {
        return CODE_SUCCESS;
    }
}

static code_t __i2c_stream_write_byte(stream_t *stream, void *out_b) {
    i2c_dev_t *dev = stream->impl;
    i2c_t *i2c = dev->i2c;
    i2c_inst_t *impl = i2c->impl;

    assert(i2c->status == I2C_STATUS_ACTIVATED);

    size_t avail = i2c_get_write_available(impl);
    
    if (avail < 1) {
        if (stream->cfg.write_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
            return error(CODE_INSUFFICIENT_SPACE, "__i2c_stream_write_byte: insufficient space available to write 1 byte and behavior set to STREAM_BEHAVIOR_ALL_OR_NOTHING");
        } else if (stream->cfg.write_behavior == STREAM_BEHAVIOR_AVAILABLE) {
            return error(CODE_INSUFFICIENT_SPACE, "__i2c_stream_write_byte: insufficient space available to write 1 byte and behavior set to STREAM_BEHAVIOR_AVAILABLE");
        } else {
            // i2c_read_byte_raw is not blocking and asserts on empty queue, so if configured to
            // wait or timeout we need to use read instead
            return __i2c_stream_write(stream, out_b, 1);
        }
    }

    i2c_write_byte_raw(impl, *((byte_t*)out_b));
    return CODE_SUCCESS;
}


static len_t __i2c_stream_read(stream_t *stream, void *out_buf, len_t size) {
    i2c_dev_t *dev = stream->impl;
    i2c_t *i2c = dev->i2c;
    i2c_inst_t *impl = i2c->impl;

    assert(i2c->status == I2C_STATUS_ACTIVATED);

    size_t avail = i2c_get_read_available(impl);

    if (size == 0) { // size of 0 indicates read available
        if (avail > 0) {
            return __i2c_stream_read(stream, out_buf, avail);
        } else {
            error(CODE_NO_DATA, "__i2c_stream_read: no data available to read");
            return 0;
        }
    }

    int read = 0;

    if (avail < size) {
        if (stream->cfg.read_behavior == STREAM_BEHAVIOR_AVAILABLE) {
            return __i2c_stream_read(stream, out_buf, avail);
        } else if (stream->cfg.read_behavior == STREAM_BEHAVIOR_ALL_OR_NOTHING) {
            error(CODE_INSUFFICIENT_DATA, "__i2c_stream_read: insufficient data available to read");
            return 0;
        }
    }

    bool nostop = has_flags(dev->flags, I2C_DEV_FLAG_NOSTOP);

    if (stream->cfg.read_behavior == STREAM_BEHAVIOR_BLOCK_TIMEOUT && stream->cfg.timeout > 0) {
        read = i2c_read_timeout_us(impl, dev->addr, out_buf, size, nostop, stream->cfg.timeout); // ticks is microseconds on the rp2040
    } else {
        read = i2c_read_blocking(impl, dev->addr, out_buf, size, nostop);
    }

    if (read == PICO_ERROR_GENERIC) {
        error(CODE_PORT_ERROR, "i2c read error in pico sdk");
    }

    return read;
}

static code_t __i2c_stream_read_byte(stream_t *stream, void *out_b) {
    i2c_dev_t *dev = stream->impl;
    i2c_t *i2c = dev->i2c;
    i2c_inst_t *impl = i2c->impl;

    assert(i2c->status == I2C_STATUS_ACTIVATED);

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
    
    *((byte_t*)out_b) = i2c_read_byte_raw(impl);
    return CODE_SUCCESS;
}

static len_t __i2c_stream_read_to_end(stream_t *stream, ibuf_t *dest) {
    return __i2c_stream_read(stream, dest->buf, 0);
}

static bool __i2c_stream_can_read(stream_t *stream) {
    i2c_dev_t *dev = stream->impl;
    i2c_t *i2c = dev->i2c;
    i2c_inst_t *impl = i2c->impl;
    assert(i2c->status == I2C_STATUS_ACTIVATED);
    return i2c_get_read_available(impl) > 0;
}

static bool __i2c_stream_can_write(stream_t *stream) {
    i2c_dev_t *dev = stream->impl;
    i2c_t *i2c = dev->i2c;
    i2c_inst_t *impl = i2c->impl;
    assert(i2c->status == I2C_STATUS_ACTIVATED);
    return i2c_get_write_available(impl) > 0;
}

static code_t __i2c_stream_seek(struct __stream *stream, stream_channel_t channel, len_t pos, void **pout) {
    return error(CODE_UNSUPPORTED, "i2c stream does not support seeking");
}

i2c_config_t hal_i2c_default_config(inst_num_t inst_num) {
    i2c_config_t config = {
        .baudrate = 100000,
        .flags = 0
    };
    return config;
}

// initializes the i2c instance and resources, but does not activate it for use
code_t hal_i2c_init(i2c_t *self) {
    i2c_inst_t *impl = I2C_GET_INST(self->inst_num);
    // i2c_init(impl, self->config.baudrate);
    self->impl = impl;
    
    // stream_init(&self->stream); // should already be initialized
    // self->stream.impl = self;
    // self->stream.read = __i2c_stream_read;
    // self->stream.read_byte = __i2c_stream_read_byte;
    // self->stream.read_to_end = __i2c_stream_read_to_end;
    // self->stream.write = __i2c_stream_write;
    // self->stream.write_byte = __i2c_stream_write_byte;
    // self->stream.can_read = __i2c_stream_can_read;
    // self->stream.can_write = __i2c_stream_can_write;
    // self->stream.can_seek = stream_caps_false;
    // self->stream.seek = __i2c_stream_seek;
    // self->stream.state = STREAM_STATE_INITIALIZED;

    return CODE_SUCCESS;
}

// activates the i2c instance for use, claiming pins and setting up the i2c hardware
code_t hal_i2c_activate(i2c_t *self) {
    if (self->status < I2C_STATUS_INITIALIZED || self->impl == NULL) {
        warn("i2c instance %u activated but not initialized, initializing now", self->inst_num);
        i2c_init_inst(self, self->inst_num);
    } else if (self->status == I2C_STATUS_ACTIVATED) {
        warn("i2c instance %u already activated", self->inst_num);
        return CODE_SUCCESS;
    }
    
    code_t result = CODE_SUCCESS;

    if (self->inst_num < 2) {
        // is a hw i2c instance, set default pins if not already set
        if (self->scl == NULL) {
            self->scl = board_get_pin(self->board, I2C_GET_DEF_SCL(self->inst_num), PIN_NUM_SCHEME_GPIO);
        }
        if (self->sda == NULL) {
            self->sda = board_get_pin(self->board, I2C_GET_DEF_SDA(self->inst_num), PIN_NUM_SCHEME_GPIO);
        }
    } else {
        // else is a bit-bang i2c instance, pins should be set by user
        // TODO: bit-bang i2c needs to be implemented, not supported in port layer
        if (self->scl == NULL) {
            return error(CODE_INVALID_PARAM, "scl pin must be set for bit-bang i2c instance");
        }
        if (self->sda == NULL) {
            return error(CODE_INVALID_PARAM, "sda pin must be set for bit-bang i2c instance");
        }
    }

    result = board_try_claim_pin(self->board, self->scl->pin_num, PIN_NUM_SCHEME_GPIO, self->scl);
    result = board_try_claim_pin(self->board, self->sda->pin_num, PIN_NUM_SCHEME_GPIO, self->sda);
    
    gpio_set_function(self->scl->pin_num, GPIO_FUNC_I2C);
    gpio_set_function(self->sda->pin_num, GPIO_FUNC_I2C);

    // TODO: is this standard expectation for i2c? ina219 expects it, but maybe it is not appropriate here
    
    gpio_set_pulls(self->scl->pin_num, true, false);
    gpio_set_pulls(self->sda->pin_num, true, false);

    i2c_init(self->impl, self->config.baudrate);
    i2c_set_slave_mode(self->impl, self->dev.mode == I2C_MODE_SLAVE, self->dev.addr);

    return CODE_SUCCESS;
}

code_t hal_i2c_reconfigure(i2c_t *self) {
    // TODO: ensure is_active
    i2c_inst_t *impl = self->impl;
    self->config.baudrate = i2c_set_baudrate(impl, self->config.baudrate);
    i2c_set_slave_mode(impl, self->dev.mode == I2C_MODE_SLAVE, self->dev.addr);

    return CODE_SUCCESS;
}

static code_t __i2c_stream_dispose(stream_t *stream) {
    // TODO: dispose i2c instance, free up pins, claims, etc.
    return CODE_SUCCESS;
}

code_t hal_i2c_dev_init(i2c_dev_t *self) {
    self->stream.impl = self;
    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE | STREAM_CAPS_DISPOSE;
    self->stream.read = __i2c_stream_read;
    self->stream.read_byte = __i2c_stream_read_byte;
    self->stream.read_to_end = __i2c_stream_read_to_end;
    self->stream.write = __i2c_stream_write;
    self->stream.write_byte = __i2c_stream_write_byte;
    self->stream.can_read = __i2c_stream_can_read;
    self->stream.can_write = __i2c_stream_can_write;
    self->stream.seek = __i2c_stream_seek;
    self->stream.state = STREAM_STATE_INITIALIZED;
    self->stream.dispose = __i2c_stream_dispose;

    // i2c_set_slave_mode(self->i2c->impl, self->mode == I2C_MODE_SLAVE, self->addr);

    return CODE_SUCCESS;
}

#endif