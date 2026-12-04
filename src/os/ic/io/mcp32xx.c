
#include "t3/ic/io/mcp32xx.h"



#if OS_CAPS(IC_MCP32xx)


static float __mcp3200_pin_get_value(input_adc_t *caller);


float mcp32xx_read_singlef(mcp32xx_t *self, uint8_t channel) {
    return (float)mcp32xx_read_single(self, channel) / MCP32xx_MAX_SAMPLE_VALUE;
}

// (4096 × VIN) / VREF
uint16_t mcp32xx_read_single(mcp32xx_t *self, uint8_t channel) {
    if (self->channels == MCP3202) {
        // TODO: revisit this, not sure if this is correct or just differs from the 3204/8...
        // the first byte transmitted to the A/D converter contains seven leading zeros before the start bit
        self->buf[0] = 0b00000001;
        self->buf[1] = MCP32xx_MODE_SGL | MCP32xx_MSBF; // must be MSBF on pico?
        if (channel > 0) {
            // set channel to 1 for any non-zero channel
            self->buf[1] |= 1 << 6;
        }
    } else {
        // MCP3204/8          BYTE0                             BYTE1                         BYTE2
        // SEND BYTES:  |0|0|0|0|0|START|SGL/DIF|D2|   |D1|D0|X|X|X | X | X |X |X |   |X |X |X |X |X |X |X |X |
        // RECV BYTES:  |?|?|?|?|?|  ?  |   ?   |? |   |? |? |?|NULL|B11|B10|B9|B8|   |B7|B6|B5|B4|B3|B2|B1|B0|
        // D0-D2: 3-bit channel select
        // SGL/DIF: 1-bit single-ended/differential select
        // START: 1-bit start bit
        // NULL: 1-bit null bit
        // B0-B11: 12-bit conversion result
        // X/?: 1-bit don't care/unknown
        self->buf[0] = 0b00000100 | (self->mode == MCP32xx_MODE_SGL ? 1 << 1 : 0) | (channel & 0b00000100) >> 2;
        self->buf[1] = (channel & 0b00000011) << 6;
    }

    byte_t read_buf[3] = {0};
    self->interface->select(self->interface, true);
    try(self->interface->read_write(self->interface, read_buf, self->buf, MCP32xx_BUFFER_SIZE));
    self->interface->select(self->interface, false);

    if (_os_code < CODE_SUCCESS) {
        error(_os_code, "failed to write to mcp32xx");
        return 0;
    }
    
    // self->spi->cs->value.set(self->spi->cs, true);

    // int result = spi_bus_read_write(self->spi, self->buf, self->buf, MCP32xx_BUFFER_SIZE);
    // if (result != MCP32xx_BUFFER_SIZE) {
    //     raise_error_msgf("read/write %i bytes instead of %i", result, MCP32xx_BUFFER_SIZE);
    // }

    // self->spi->cs->value.set(self->spi->cs, false);

    return ((read_buf[1] & 0b00001111) << 8) | read_buf[2];
}

int32_t mcp32xx_readf(mcp32xx_t *self, uint8_t channel, float *buf, uint32_t len, uint32_t start) {
    int read = 0;
    for (int i = 0; i < len; i++) {
        buf[start + i] = mcp32xx_read_singlef(self, channel);
        read++;
    }
    return read;
}

int32_t mcp32xx_read(mcp32xx_t *self, uint8_t channel, uint16_t *buf, uint32_t len, uint32_t start) {
    int read = 0;
    for (int i = 0; i < len; i++) {
        buf[start + i] = mcp32xx_read_single(self, channel);
        read++;
    }
    return read;
}

// mcp32xx_t *mcp32xx_create(mcp32xx_channels_t model, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, baudrate_t baudrate) {
//     spi_bus_t *spi = spi_create(sck, mosi, miso, cs);
//     spi->config.baudrate = baudrate;
//     spi_bus_configure(spi);
//     return mcp32xx_create_spi(model, spi);
// }

// mcp32xx_t *mcp32xx_create_spi(mcp32xx_channels_t model, spi_bus_t *spi) {
//     mcp32xx_t* self = mem->alloc(sizeof(mcp32xx_t));
//     return mcp32xx_init_spi(self, model, spi);
// }

// mcp32xx_t *mcp32xx_init(mcp32xx_t* self, mcp32xx_channels_t model, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, baudrate_t baudrate) {
//     spi_bus_t *spi = spi_create(sck, mosi, miso, cs);
//     spi->config.baudrate = baudrate;
//     spi_bus_configure(spi);
//     return mcp32xx_init_spi(self, model, spi);
// }

// mcp32xx_t *mcp32xx_init_spi(mcp32xx_t* self, mcp32xx_channels_t model, spi_bus_t *spi) {
//     // Init pins
//     self->spi = spi;
//     // toggle cs high/low to ensure chip is ready 
//     self->channels = model;
//     self->spi->cs->value.set(self->spi->cs, true);
//     self->spi->cs->value.set(self->spi->cs, false);

//     // set reading function
//     // self->read = mcp32xx_read_single;

//     spi->config.bitorder = BIT_ORDER_MSB;
//     spi->config.data_bits = SERIAL_DATABITS_8;
//     spi->config.phase = SERIAL_PHASE_0;
//     spi->config.polarity = SERIAL_POLARITY_0;
//     spi_bus_configure(self->spi); // necessary?

//     return self;
// }

static float __mcp32xx_adc_ctrl_read_ch(adc_ctrl_t *self, inst_num_t channel) {
    mcp32xx_t *mcp32xx = (mcp32xx_t*)self->impl;
    return mcp32xx_read_singlef(mcp32xx, channel);
}

code_t mcp32xx_init(mcp32xx_t *self, serial_interface_t *interface, mcp32xx_config_t *config) {
    validates(interface != NULL, "interface cannot be NULL");

    if (config == NULL) {
        config = &MCP32xx_CONFIG();
    }
    
    self->interface = interface;
    self->channels = config->channels;
    self->mode = config->mode;
    self->polarity = config->polarity;
    
    config->adc_ctrl_config.impl = self;
    config->adc_ctrl_config.num_channels = self->channels;
    if (config->adc_ctrl_config.clock_div == 0) {
        config->adc_ctrl_config.clock_div = 1.0f;
    }
    config->adc_ctrl_config.read_channel = __mcp32xx_adc_ctrl_read_ch;
    try_fail(adc_ctrl_init(&self->adc_ctrl, &config->adc_ctrl_config));

    for (int i = 0; i < self->channels; i++) {
        self->adc_ctrl.channels[i].get_value = &__mcp3200_pin_get_value;
    }

    return CODE_SUCCESS;
}

uint32_t mcp32xx_get_max_baud_rate(float vref) {
    if (vref > MCP32xx_MAX_VCC || vref < MCP32xx_MIN_VCC) {
        raise_error_msgf("invalid vref, must be between %f and %f", MCP32xx_MIN_VCC, MCP32xx_MAX_VCC);
        return 0;
    }

    float vccp = (vref - MCP32xx_MIN_VCC) / (MCP32xx_MAX_VCC - MCP32xx_MIN_VCC);
    return (int32_t)(MCP32xx_MAX_SAMPLE_RATE_2_7V + ((MCP32xx_MAX_SAMPLE_RATE_5V - MCP32xx_MAX_SAMPLE_RATE_2_7V) * vccp));
}

void mcp32xx_dispose(mcp32xx_t *self) {
    if (self->interface != NULL) {
        self->interface->dispose(self->interface);
        self->interface = NULL;
    }
}


//**** PIN FUNCTIONS ****//
static float __mcp3200_pin_get_value(input_adc_t *caller) {
    input_adc_t *input = (input_adc_t*)caller;
    if (input->ctrl->impl == NULL) {
        printf("mcp32xx not initialized for input_adc_t");
        return 0;
    }
    mcp32xx_t *self = (mcp32xx_t*)input->ctrl->impl;
    input->last_value = (float)mcp32xx_read_single(self, input->channel) / 0xfff;
    return input->last_value;
}

input_adc_t *mcp32xx_get_pin(mcp32xx_t *self, pin_req_t channel) {
    if (channel > self->channels) {
        printf("invalid channel: %lu for mcp3200 model: %u", channel, self->channels);
        return NULL;
    }

    return adc_ctrl_get_ch(&self->adc_ctrl, channel);
    
    // input_adc_t *input = mem->alloc(sizeof(input_adc_t));
    // input->channel = channel;
    // input->get_value = &__mcp3200_pin_get_value;

    // return input;
}
#endif
