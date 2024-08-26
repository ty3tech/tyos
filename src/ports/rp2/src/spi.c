#include "t3/rp2/spi.h"
#include "t3/rp2/time.h"
#include "t3/rp2/irq.h"
#include "t3/io/spi.h"
#include "t3/io/board.h"
#include "t3/hal/serial.h"
#include "t3/hal/stream.h"
#include "t3/stream.h"
#include "t3/io/irq.h"

#define IO_SPI_NO_INSTANCE 0xff
#define SPI_STREAM_BUF_SIZE 32
#ifndef SPI_DEF_BAUDRATE
#endif

#define SPI_DEF_TIMEOUT_MS 2000

void __spi0_irq_rx_handler();
void __spi1_irq_rx_handler();

spi_t *spi0_inst = NULL;
spi_t *spi1_inst = NULL;

#define SPI_GET_IMPL(n) \
(n == 0 ? spi0 : \
(n == 1 ? spi1 : NULL))

#define SPI_GET_IRQ(n) \
(n == 0 ? SPI0_IRQ : \
(n == 1 ? SPI1_IRQ : 0))

#define SPI_GET_IRQ_HANDLER(n) \
(n == 0 ? &__spi0_irq_rx_handler : \
(n == 1 ? &__spi1_irq_rx_handler : NULL))

#define SPI_SET_INST(n, inst) \
if (n == 0) spi0_inst = inst; \
else if (n == 1) spi1_inst = inst

#define SPI_GET_INST(n) \
(n == 0 ? spi0_inst : \
(n == 1 ? spi1_inst : NULL))

#define SPI_GET_DEF_SCK(n) \
(n == 0 ? 2 : \
(n == 1 ? 10 : -1))

#define SPI_GET_DEF_MOSI(n) \
(n == 0 ? 3 : \
(n == 1 ? 11 : -1))

#define SPI_GET_DEF_MISO(n) \
(n == 0 ? 4 : \
(n == 1 ? 12 : -1))

#define SPI_GET_DEF_CS(n) \
(n == 0 ? 5 : \
(n == 1 ? 13 : -1))

spi_config_t __spi_default_config = {
    .baudrate = SPI_DEF_BAUDRATE,
    .bitorder = BIT_ORDER_MSB,
    .data_bits = SERIAL_DATABITS_8,
    .phase = SPI_PHASE_0,
    .polarity = SPI_POLARITY_0,
    .mode = SPI_MODE_MASTER
};


static bool __wait_for_tx(spi_t *self, stream_t *stream) {
    if (stream->cfg.timeout == 0) {
        return true;
    }
    spi_inst_t *inst = self->impl;
    stopwatch_timer_t timer = {0};
    stopwatch_timer_init(&timer, &sys.clk, "spi_tx", stream->cfg.timeout, TIME_PREC_TICKS, true);

    while (!spi_is_writable(inst)) {
        if (stopwatch_timer_has_elapsed(&timer)) {
            return false;
        }
        tight_loop_contents();
    }

    return true;
}

static bool __wait_for_rx(spi_t *self, stream_t *stream) {
    if (stream->cfg.timeout == 0) {
        return true;
    }
    spi_inst_t *inst = self->impl;
    stopwatch_timer_t timer = {0};
    stopwatch_timer_init(&timer, &sys.clk, "spi_rx", stream->cfg.timeout, TIME_PREC_TICKS, true);

    while (!spi_is_readable(inst)) {
        if (stopwatch_timer_has_elapsed(&timer)) {
            return false;
        }
        tight_loop_contents();
    }

    return true;
}


code_t __spi_stream_read_byte(stream_t *stream, byte_t *out) {
    spi_t *self = (spi_t*)stream->impl;
    if (hal_spi_read_write(self, out, stream->output, 1) > 0) {
        return CODE_SUCCESS;
    } else {
        return CODE_NO_DATA;
    }
}

code_t __spi_stream_write_byte(stream_t *stream, byte_t *byte) {
    spi_t *self = (spi_t*)stream->impl;
    if (hal_spi_read_write(self, stream->input, byte, 1) > 0) {
        return CODE_SUCCESS;
    } else {
        return CODE_ERROR;
    }
}

byte_t *__spi_read_to_end(spi_t *self, byte_t *buf, unsigned int buf_len, unsigned int *read_len, bool auto_resize) {
    spi_inst_t *inst = self->impl;
    unsigned int total = 0;

    if (buf == NULL) {
        buf = talloc(sizeof(byte_t) * SPI_STREAM_BUF_SIZE);
    }

    bytes_t *data_out = (bytes_t*)self->stream.output;
    if (data_out->size != buf_len) {
        bytes_realloc(data_out, buf_len);
    }

    while (spi_is_readable(inst)) {
        int read = hal_spi_read_write(self, buf + total, data_out->buf, 1);
        if (read > 0) {
            if (total >= buf_len) {
                if (auto_resize) {
                    buf_len += SPI_STREAM_BUF_SIZE;
                    buf = trealloc(buf, buf_len + SPI_STREAM_BUF_SIZE);
                } else {
                    break;
                }
            }
            
            total += read;
        }
    }

    *read_len = total;
    return buf;
}

code_t __spi_stream_read(stream_t *stream, void *pdata, len_t size) {
    spi_t *self = (spi_t*)stream->impl;
    spi_inst_t *inst = self->impl;
    len_t max_size = 0;

    if (pdata == NULL) {
        pdata = ((bytes_t*)stream->input)->buf;
        max_size = ((bytes_t*)stream->input)->size;
    }

    len_t read = 0;

    while (read < size && (spi_is_readable(inst) || __wait_for_rx(self, stream))) {
        if (max_size > 0 && read >= max_size) {
            return CODE_OVERFLOW;
        }
        read += spi_read_blocking(inst, 0, pdata + read, 1);
    }
    if (read < size) {
        return CODE_TIMEOUT;
    }

    return CODE_SUCCESS;
}

code_t __spi_stream_write(stream_t *stream, void *pdata, len_t size) {
    spi_t *self = (spi_t*)stream->impl;
    spi_inst_t *inst = self->impl;
    len_t max_size = 0;

    if (pdata == NULL) {
        pdata = ((bytes_t*)stream->input)->buf;
        max_size = ((bytes_t*)stream->input)->size;
    }

    len_t written = 0;

    // TODO: write available data in chunks instead of one by one?
    while (written < size && (spi_is_writable(inst) || __wait_for_tx(self, stream))) {
        if (max_size > 0 && written >= max_size) {
            return CODE_OVERFLOW;
        }
        written += spi_write_blocking(inst, pdata + written, 1);
    }

    if (written < size) {
        return CODE_TIMEOUT;
    }
    return CODE_SUCCESS;
}

void __spi_irq_rx_handler(spi_t *self) {
    // TODO: implement ring buffer like uart?
    if (self != NULL) {
        int size = 0;
        byte_t *data = __spi_read_to_end(self, NULL, 0, &size, true);
        bytes_t rxdata = { data, size };
        event_manager_emit(&self->irq->events, &IRQ_EVENT_RX, self, &rxdata);
        // event_emit(&self->irq_rx.on_trigger, &self->irq_rx, &rxdata);
        tfree(data);
    }
}

void __spi0_irq_rx_handler() {
    __spi_irq_rx_handler(SPI_GET_INST(0));
}

void __spi1_irq_rx_handler() {
    __spi_irq_rx_handler(SPI_GET_INST(1));
}

void __spi_irq_init(spi_t *self) {
    spi_inst_t *inst = self->impl;
    self->irq = board_get_irq(sys.board, SPI_GET_IRQ(self->inst_num));
    self->irq->impl = self;
    self->irq->handler = SPI_GET_IRQ_HANDLER(self->inst_num);
    
    // self->irq_rx.type = IRQ_TYPE_SPI;
    // self->irq_rx.inst_num = SPI_GET_IRQ(self->inst_num);
    // self->irq_rx.impl = self;
    // self->irq_rx.priority = 0;
    // self->irq_rx.enabled = false;
    // self->irq_rx.handler = SPI_GET_IRQ_HANDLER(self->inst_num);
    // event_init(&self->irq_rx.on_trigger);
}

void hal_spi_default_config(spi_config_t *config) {
    *config = __spi_default_config;

    // config->baudrate = SPI_DEF_BAUDRATE;
    // config->bitorder = BIT_ORDER_MSB;
    // config->data_bits = SERIAL_DATABITS_8;
    // config->phase = SPI_PHASE_0;
    // config->polarity = SPI_POLARITY_0;
}

code_t hal_spi_activate(spi_t *self) {
    if (self->impl == NULL || self->inst_num == IO_SPI_NO_INSTANCE) {
        // try to determine spi inst from selected pins
        inst_num_t instance_index = IO_SPI_NO_INSTANCE;

        if (self->sck != NULL && self->sck->pin_num % 4 == 2) {
            instance_index = (self->sck->pin_num / 8) % 2;
        }
        if (self->mosi != NULL) {
            // Make sure the set MOSI matches the clock settings.
            if (self->mosi->pin_num % 4 != 3 ||
                (self->mosi->pin_num / 8) % 2 != instance_index) {
                instance_index = IO_SPI_NO_INSTANCE;
            }
        }
        if (self->miso != NULL) {
            // Make sure the set MOSI matches the clock settings.
            if (self->miso->pin_num % 4 != 0 ||
                (self->miso->pin_num / 8) % 2 != instance_index) {
                instance_index = IO_SPI_NO_INSTANCE;
            }
        }

        // TODO: Check to see if we're sharing the SPI with a native APA102.

        if (instance_index == IO_SPI_NO_INSTANCE) {
            raise_error_msg("invalid spi pins specified");
            return CODE_INVALID_PARAM;
        }

        self->impl = SPI_GET_IMPL(instance_index);
        self->inst_num = instance_index;
    }
    
    if (self->impl == NULL || (self->inst_num != 0 && self->inst_num != 1)) {
        raise_error_msg("invalid SPI instance");
    } else if ((spi_get_hw(self->impl)->cr1 & SPI_SSPCR1_SSE_BITS) != 0) {
        raise_error_msg("SPI instance in use");
    } else {
        spi_validate_config(&self->config);

        // self->config.baudrate = self->actual_baudrate;
        // self->config.data_bits = SERIAL_DATABITS_8;
        // self->config.polarity = SPI_POLARITY_0;
        // self->config.phase = SPI_PHASE_0;
        // self->config.bitorder = BIT_ORDER_MSB;

        code_t result = CODE_SUCCESS;

        if (self->mosi == NULL && self->miso == NULL && self->sck == NULL) {
            debug("spi%u activating with default pins", self->inst_num);
            hal_spi_default_pins(self);
        }

        // if (self->board != NULL) {
        //     if (self->mosi == NULL) {
        //         self->mosi = board_get_pin(self->board, SPI_GET_DEF_MOSI(self->inst_num));
        //     }
        //     if (self->miso == NULL) {
        //         self->miso = board_get_pin(self->board, SPI_GET_DEF_MISO(self->inst_num));
        //     }
        //     if (self->cs == NULL) {
        //         self->cs = board_get_pin(self->board, SPI_GET_DEF_CS(self->inst_num));
        //     }
        //     if (self->sck == NULL) {
        //         self->sck = board_get_pin(self->board, SPI_GET_DEF_SCK(self->inst_num));
        //     }

        //     io_pin_t *pins[4] = { self->mosi, self->miso, self->cs, self->sck };
        //     for (int i = 0; i < 4; i++) {
        //         if (pins[i] == NULL) {
        //             warn("spi%u does not have a valid pin (index %u)", self->inst_num, i);
        //         } else {
        //             result = board_claim_pin(self->board, pins[i]->pin_num, NULL);

        //             if (result != CODE_SUCCESS) {
        //                 error(result, "spi%u failed to claim pin%u (index %u)", self->inst_num, pins[i]->pin_num, i);
        //             }
        //         }
        //     }
        // }
        
        io_pin_t *pins[4] = { self->mosi, self->miso, self->cs, self->sck };
        for (int i = 0; i < 4; i++) {
            if (pins[i] == NULL) {
                warn("spi%u does not have a valid pin (index %u)", self->inst_num, i);
            } else {
                code_t claim_result = board_claim_pin(self->board, pins[i]->pin_num, NULL);
                
                if (claim_result != CODE_SUCCESS) {
                    // TODO: should this fail the activation?
                    error(claim_result, "spi%u failed to claim pin%u (index %u)", self->inst_num, pins[i]->pin_num, i);
                }
            }
        }
        
        // TODO: need a system to record what pins are in use and for what purpose so we don't accidentally overwrite them.
        if (self->sck != NULL) {
            io_pin_set_function(self->sck->pin_num, IO_PIN_FUNC_SPI);
        } 
        // else if (!io_pin_is_locked(SPI_GET_DEF_SCK(self->inst_num))) {
        //     io_pin_set_function(SPI_GET_DEF_SCK(self->inst_num), IO_PIN_FUNC_SPI);
        // }
        if (self->mosi != NULL) {
            io_pin_set_function(self->mosi->pin_num, IO_PIN_FUNC_SPI);
        } 
        // else if (!io_pin_is_locked(SPI_GET_DEF_MOSI(self->inst_num))) {
        //     io_pin_set_function(SPI_GET_DEF_MOSI(self->inst_num), IO_PIN_FUNC_SPI);
        // }
        if (self->miso != NULL) {
            io_pin_set_function(self->miso->pin_num, IO_PIN_FUNC_SPI);
        } 
        // else if (!io_pin_is_locked(SPI_GET_DEF_MISO(self->inst_num))) {
        //     io_pin_set_function(SPI_GET_DEF_MISO(self->inst_num), IO_PIN_FUNC_SPI);
        // }
        if (self->cs != NULL) {
            io_pin_set_pull(self->cs, IO_PULL_UP);
            self->cs->active_high = false;
            io_pin_set_active(self->cs, false);
            io_pin_set_function(self->cs->pin_num, IO_PIN_FUNC_SPI);
        } 
        // else if (!io_pin_is_locked(SPI_GET_DEF_CS(self->inst_num))) {
        //     io_pin_set_function(SPI_GET_DEF_CS(self->inst_num), IO_PIN_FUNC_SPI);
        // }


        self->actual_baudrate = spi_init(self->impl, self->config.baudrate);

        if (self->actual_baudrate != self->config.baudrate) {
            warn("spi%u requested baudrate=%u, actual baudrate=%u", self->inst_num, self->actual_baudrate, self->config.baudrate);
        }
        

        // if any config values are not set to the rp2040 spi defaule, re-configure the spi instance now
        if (self->config.bitorder != __spi_default_config.bitorder || 
            self->config.data_bits != __spi_default_config.data_bits || 
            self->config.phase != __spi_default_config.phase || 
            self->config.polarity != __spi_default_config.polarity ||
            self->config.mode != __spi_default_config.mode) {
            spi_configure(self);
        }

        // stream_init(&self->stream);
        // self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
        // self->stream.cfg.timeout = time_convert(SPI_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
        // self->stream.impl = self;
        // self->stream.input = bytes_alloc(SPI_STREAM_BUF_SIZE);
        // self->stream.output = bytes_alloc(SPI_STREAM_BUF_SIZE);
        // self->stream.read_byte = &__spi_stream_read_byte;
        // self->stream.write_byte = &__spi_stream_write_byte;
        // self->stream.read = &__spi_stream_read;
        // self->stream.write = &__spi_stream_write;

        // SPI_SET_INST(inst_num, self);

        // __spi_irq_init(self);

        return result;
    }
}

code_t hal_spi_default_pins(spi_t *self) {
    if (self->board != NULL) {
        code_t result = CODE_SUCCESS;

        if (self->mosi == NULL) {
            self->mosi = board_get_pin(self->board, SPI_GET_DEF_MOSI(self->inst_num));
        }
        if (self->miso == NULL) {
            self->miso = board_get_pin(self->board, SPI_GET_DEF_MISO(self->inst_num));
        }
        if (self->cs == NULL) {
            self->cs = board_get_pin(self->board, SPI_GET_DEF_CS(self->inst_num));
        }
        if (self->sck == NULL) {
            self->sck = board_get_pin(self->board, SPI_GET_DEF_SCK(self->inst_num));
        }

        io_pin_t *pins[4] = { self->mosi, self->miso, self->cs, self->sck };
        for (int i = 0; i < 4; i++) {
            if (pins[i] == NULL) {
                warn("spi%u does not have a valid pin (index %u)", self->inst_num, i);
            } else {
                code_t claim_result = board_claim_pin(self->board, pins[i]->pin_num, NULL);

                if (claim_result != CODE_SUCCESS) {
                    result = error(claim_result, "spi%u failed to claim pin%u (index %u)", self->inst_num, pins[i]->pin_num, i);
                }
            }
        }

        return result;
    } else {
        return error(CODE_NULL_REF, "spi%u has no valid board assigned", self->inst_num);
    }
}

void hal_spi_init(spi_t *self) {
    self->impl = SPI_GET_IMPL(self->inst_num);
    
    self->stream.cfg.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
    self->stream.cfg.timeout = time_convert(SPI_DEF_TIMEOUT_MS, TIME_PREC_MS, TIME_PREC_TICKS);
    self->stream.impl = self;
    self->stream.input = bytes_alloc(SPI_STREAM_BUF_SIZE);
    self->stream.output = bytes_alloc(SPI_STREAM_BUF_SIZE);
    self->stream.read_byte = &__spi_stream_read_byte;
    self->stream.write_byte = &__spi_stream_write_byte;
    self->stream.read = &__spi_stream_read;
    self->stream.write = &__spi_stream_write;

    SPI_SET_INST(self->inst_num, self);

    __spi_irq_init(self);
}




int hal_spi_read_write(spi_t *self, byte_t *read_buf, byte_t *write_buf, size_t size) {
    spi_inst_t *inst = self->impl;
    return spi_write_read_blocking(inst, write_buf, read_buf, size);
}

void hal_spi_configure(spi_t *self) {
    spi_validate_config(&self->config);

    spi_set_slave(self->impl, self->config.mode == SPI_MODE_SLAVE);
    
    if (self->config.baudrate != self->actual_baudrate) {
        self->actual_baudrate = spi_set_baudrate((spi_inst_t*)self->impl, self->config.baudrate);
        self->config.baudrate = self->actual_baudrate;
    }

    spi_set_format((spi_inst_t*)self->impl, self->config.data_bits, self->config.polarity, self->config.phase, self->config.bitorder);
}

void hal_spi_deinit(spi_t *self) {
    spi_deinit((spi_inst_t*)self->impl);
}

int hal_spi_write(spi_t *self, byte_t *buf, size_t size) {
    return spi_write_blocking((spi_inst_t*)self->impl, buf, size);
}

code_t rp2_spi_irq_enable(irq_t *irq, bool enable) {
    spi_t *self = irq->impl;
    spi_inst_t *inst = self->impl;
    self->irq->enabled = enable;

    if (enable) {

    } else {

    }
    self->irq->inst_num = SPI_GET_IRQ(self->inst_num);
    self->irq->handler = SPI_GET_IRQ_HANDLER(self->inst_num);
    irq_set_exclusive_handler(self->irq->inst_num, self->irq->handler);
    irq_set_priority(self->irq->inst_num, self->irq->priority);
    irq_set_enabled(self->irq->inst_num, enable);

    //     // Enable SPI0_IRQ
    // pio_set_irqn_source_enabled(SPI0_IRQ, true);

    // // Configure SPI0_IRQ to trigger on data reception
    // pio_set_irq_handler(SPI0_IRQ, my_spi0_irq_handler);

    return CODE_SUCCESS;
}

code_t spi_irq_rx_enable(irq_t *irq) {
    spi_t *self = irq->impl;
    spi_inst_t *inst = self->impl;
    self->irq->enabled = true;
    self->irq->inst_num = SPI_GET_IRQ(self->inst_num);
    self->irq->handler = SPI_GET_IRQ_HANDLER(self->inst_num);
    irq_set_exclusive_handler(self->irq->inst_num, self->irq->handler);
    irq_set_priority(self->irq->inst_num, self->irq->priority);
    irq_set_enabled(self->irq->inst_num, true);

    //     // Enable SPI0_IRQ
    // pio_set_irqn_source_enabled(SPI0_IRQ, true);

    // // Configure SPI0_IRQ to trigger on data reception
    // pio_set_irq_handler(SPI0_IRQ, my_spi0_irq_handler);

    return CODE_SUCCESS;
}