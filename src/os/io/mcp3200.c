#ifdef T3_MOD_IO_MCP3200

#include "t3/io/mcp3200.h"

#ifdef HAL_CAPS_SPI
float mcp3200_read_singlef(mcp3200_t *self, uint8_t channel) {
    return (float)mcp3200_read_single(self, channel) / MCP3200_MAX_SAMPLE_VALUE;
}

uint16_t mcp3200_read_single(mcp3200_t *self, uint8_t channel) {
    if (self->channels == MCP3202) {
        // the first byte transmitted to the A/D converter contains seven leading zeros before the start bit
        self->buf[0] = 0b00000001;
        self->buf[1] = MCP3200_MODE_SGL | MCP3200_MSBF; // must be MSBF on pico?
        if (channel > 0) {
            // set channel to 1 for any non-zero channel
            self->buf[1] |= 1 << 6;
        }
    }
    
    self->spi->cs->value.set(self->spi->cs, true);

    int result = spi_read_write(self->spi, self->buf, self->buf, MCP3200_BUFFER_SIZE);
    if (result != MCP3200_BUFFER_SIZE) {
        raise_error_msgf("read/write %i bytes instead of %i", result, MCP3200_BUFFER_SIZE);
    }

    self->spi->cs->value.set(self->spi->cs, false);

    return ((self->buf[1] & 0b00001111) << 8) | self->buf[2];
}

int32_t mcp3200_readf(mcp3200_t *self, uint8_t channel, float *buf, uint32_t len, uint32_t start) {
    int read = 0;
    for (int i = 0; i < len; i++) {
        buf[start + i] = mcp3200_read_singlef(self, channel);
        read++;
    }
    return read;
}

int32_t mcp3200_read(mcp3200_t *self, uint8_t channel, uint16_t *buf, uint32_t len, uint32_t start) {
    int read = 0;
    for (int i = 0; i < len; i++) {
        buf[start + i] = mcp3200_read_single(self, channel);
        read++;
    }
    return read;
}

mcp3200_t *mcp3200_create(mcp3200_channels_t model, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, baudrate_t baudrate) {
    spi_t *spi = spi_create(sck, mosi, miso, cs);
    spi->config.baudrate = baudrate;
    spi_configure(spi);
    return mcp3200_create_spi(model, spi);
}

mcp3200_t *mcp3200_create_spi(mcp3200_channels_t model, spi_t *spi) {
    mcp3200_t* self = talloc(sizeof(mcp3200_t));
    return mcp3200_init_spi(self, model, spi);
}

mcp3200_t *mcp3200_init(mcp3200_t* self, mcp3200_channels_t model, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, baudrate_t baudrate) {
    spi_config_t config = { .baudrate = baudrate };
    spi_t *spi = spi_create(sck, mosi, miso, cs);
    spi->config.baudrate = baudrate;
    spi_configure(spi);
    return mcp3200_init_spi(self, model, spi);
}

mcp3200_t *mcp3200_init_spi(mcp3200_t* self, mcp3200_channels_t model, spi_t *spi) {
    // Init pins
    self->spi = spi;
    // toggle cs high/low to ensure chip is ready 
    self->channels = model;
    self->spi->cs->value.set(self->spi->cs, true);
    self->spi->cs->value.set(self->spi->cs, false);

    // set reading function
    // self->read = mcp3200_read_single;

    spi->config.bitorder = BIT_ORDER_MSB;
    spi->config.data_bits = SERIAL_DATABITS_8;
    spi->config.phase = SPI_PHASE_0;
    spi->config.polarity = SPI_POLARITY_0;
    spi_configure(self->spi); // necessary?

    return self;
}


uint32_t mcp3200_get_max_baud_rate(float vcc) {
    if (vcc > MCP3200_MAX_VCC || vcc < MCP3200_MIN_VCC) {
        raise_error_msgf("invalid vcc, must be between %f and %f", MCP3200_MIN_VCC, MCP3200_MAX_VCC);
        return 0;
    }

    float vccp = (vcc - MCP3200_MIN_VCC) / (MCP3200_MAX_VCC - MCP3200_MIN_VCC);
    return (int32_t)(MCP3200_MAX_SAMPLE_RATE_2_7V + ((MCP3200_MAX_SAMPLE_RATE_5V - MCP3200_MAX_SAMPLE_RATE_2_7V) * vccp));
}

void mcp3200_dispose(mcp3200_t **mcp3008) {
    if (mcp3008 && *mcp3008) {
        spi_dispose((*mcp3008)->spi);
        free(*mcp3008);
        *mcp3008 = NULL;
    }
}


//**** PIN FUNCTIONS ****//
static float _mcp3200_pin_get_value(void *caller) {
    input_adc_t *input = (input_adc_t*)caller;
    mcp3200_t *self = (mcp3200_t*)input->parent;
    input->last_value = (float)mcp3200_read_single(self, input->channel) / 0xfff;
    return input->last_value;
}

input_adc_t *mcp3200_get_pin(mcp3200_t *self, pin_req_t channel) {
    if (channel > self->channels) {
        printf("invalid channel: %i for mcp3200 model: %i", channel, self->channels);
        channel = self->channels - 1;
    }

    input_adc_t *input = talloc(sizeof(input_adc_t));
    input->parent = self;
    input->channel = channel;
    input->get_value = &_mcp3200_pin_get_value;

    return input;
}
#endif

#endif