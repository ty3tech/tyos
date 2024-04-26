#include "t3/rp2/spi.h"
#include "t3/io/spi.h"
#include "t3/hal/serial.h"
#include "t3/hal/stream.h"
#include "t3/io/stream.h"
#include "t3/io/irq.h"

#define IO_SPI_NO_INSTANCE 0xff
#define SPI_STREAM_BUF_SIZE 32
#ifndef SPI_DEF_BAUDRATE
#endif

void __spi0_irq_rx_handler();
void __spi1_irq_rx_handler();

spi_t *spi0_inst;
spi_t *spi1_inst;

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


int __spi_stream_read_byte(stream_t *stream) {
    spi_t *self = (spi_t*)stream->impl;
    uint8_t byte = 0;
    hal_spi_read_write(self, &byte, stream->output, 1);
    return byte;
}

int __spi_stream_write_byte(stream_t *stream, uint8_t byte) {
    spi_t *self = (spi_t*)stream->impl;
    hal_spi_read_write(self, stream->input, &byte, 1);
    return 1;
}

int __spi_stream_read(stream_t *stream, byte_t *buf, unsigned int len) {
    spi_t *self = (spi_t*)stream->impl;
    if (buf == NULL) {
        if (len > SPI_STREAM_BUF_SIZE) {
            raise_error_msgf("stream read buffer size %i exceeds max size %i", len, SPI_STREAM_BUF_SIZE);
            return -1;
        } else {
            buf = (byte_t*)stream->input;
        }
    }
    return hal_spi_read_write(self, buf, stream->output, len);
}

int __spi_stream_write(stream_t *stream, byte_t *buf, unsigned int len) {
    spi_t *self = (spi_t*)stream->impl;
    if (buf == NULL) {
        if (len > SPI_STREAM_BUF_SIZE) {
            raise_error_msgf("stream write buffer size %i exceeds max size %i", len, SPI_STREAM_BUF_SIZE);
            return -1;
        } else {
            buf = (byte_t*)stream->output;
        }
    }
    return hal_spi_read_write(self, stream->input, buf, len);
}

byte_t *__spi_read_to_end(spi_t *self, unsigned int *len) {
    spi_inst_t *inst = self->impl;
    unsigned int total = 0;

    byte_t *result = NULL;
    byte_t *buf = (byte_t*)self->stream.input;

    while (spi_is_readable(inst)) {
        int read = hal_spi_read_write(self, buf, self->stream.output, SPI_STREAM_BUF_SIZE);
        if (read > 0) {
            result = trealloc(result, total);
            memcpy(result + total, buf, read);
            total += read;
        }
    }

    *len = total;
    return result;
}

void __spi_irq_rx_handler(spi_t *self) {
    if (self != NULL) {
        int len = 0;
        byte_t *data = __spi_read_to_end(self, &len);
        bytes_t rxdata = { data, len };
        event_emit(&self->irq_rx.on_trigger, &self->irq_rx, &rxdata);
        tfree(data, sizeof(byte_t) * len);
    }
}

void __spi0_irq_rx_handler() {
    __spi_irq_rx_handler(SPI_GET_INST(0));
}

void __spi1_irq_rx_handler() {
    __spi_irq_rx_handler(SPI_GET_INST(1));
}

void __spi_init(spi_t *self, spi_inst_t *inst, inst_num_t inst_num) {
    if (inst == NULL) {
        raise_error_msg("invalid SPI instance");
    } else if ((spi_get_hw(inst)->cr1 & SPI_SSPCR1_SSE_BITS) != 0) {
        raise_error_msg("SPI instance in use");
    } else {
        spi_validate_config(&self->config);

        self->impl = inst;
        self->inst_num = inst_num;
        self->actual_baudrate = spi_init(inst, self->config.baudrate);

        self->config.baudrate = self->actual_baudrate;
        self->config.data_bits = SERIAL_DATABITS_8;
        self->config.polarity = SPI_POLARITY_0;
        self->config.phase = SPI_PHASE_0;
        self->config.bitorder = BIT_ORDER_MSB;

        if (self->sck != NULL) {
            gpio_set_function(self->sck->pin_num, GPIO_FUNC_SPI);
        }
        if (self->mosi != NULL) {
            gpio_set_function(self->mosi->pin_num, GPIO_FUNC_SPI);
        }
        if (self->miso != NULL) {
            gpio_set_function(self->miso->pin_num, GPIO_FUNC_SPI);
        }
        if (self->cs != NULL) {
            gpio_set_function(self->cs->pin_num, GPIO_FUNC_SPI);
        }

        stream_init(&self->stream);
        self->stream.caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
        self->stream.impl = self;
        self->stream.input = talloc(sizeof(byte_t) * SPI_STREAM_BUF_SIZE);
        self->stream.output = talloc(sizeof(byte_t) * SPI_STREAM_BUF_SIZE);
        self->stream.read_byte = &__spi_stream_read_byte;
        self->stream.write_byte = &__spi_stream_write_byte;
        self->stream.read = &__spi_stream_read;
        self->stream.write = &__spi_stream_write;

        SPI_SET_INST(inst_num, self);
    }
}

void hal_spi_init_inst(spi_t *self, inst_num_t inst_num_t) {
    // TODO: Implement this function
    __spi_init(self, SPI_GET_IMPL(inst_num_t), inst_num_t);
}

void hal_spi_init(spi_t *self) {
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
        return;
    }

    spi_inst_t *inst = SPI_GET_IMPL(instance_index);

    __spi_init(self, inst, instance_index);
}

void hal_spi_default_config(spi_config_t *config) {
    config->baudrate = SPI_DEF_BAUDRATE;
    config->bitorder = BIT_ORDER_MSB;
    config->data_bits = SERIAL_DATABITS_8;
    config->phase = SPI_PHASE_0;
    config->polarity = SPI_POLARITY_0;
}

int hal_spi_read_write(spi_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len) {
    spi_inst_t *inst = self->impl;
    return spi_write_read_blocking(inst, read_buf, write_buf, len);
}

void hal_spi_configure(spi_t *self) {
    spi_validate_config(&self->config);
    
    if (self->config.baudrate != self->actual_baudrate) {
        self->actual_baudrate = spi_set_baudrate((spi_inst_t*)self->impl, self->config.baudrate);
        self->config.baudrate = self->actual_baudrate;
    }
     
    spi_set_format((spi_inst_t*)self->impl, self->config.data_bits, self->config.polarity, self->config.phase, self->config.bitorder);
}
 
void hal_spi_deinit(spi_t *self) {
    spi_deinit((spi_inst_t*)self->impl);
}

int hal_spi_write(spi_t *self, uint8_t *buf, size_t len) {
    return spi_write_blocking((spi_inst_t*)self->impl, buf, len);
}

code_t spi_irq_rx_enable(irq_t *irq) {
    spi_t *self = irq->impl;
    spi_inst_t *inst = self->impl;
    self->irq_rx.enabled = true;
    self->irq_rx.id = SPI_GET_IRQ(self->inst_num);
    self->irq_rx.handler = SPI_GET_IRQ_HANDLER(self->inst_num);
    irq_set_exclusive_handler(self->irq_rx.id, self->irq_rx.handler);
    irq_set_priority(self->irq_rx.id, self->irq_rx.priority);
    irq_set_enabled(self->irq_rx.id, true);
    return CODE_SUCCESS;
}