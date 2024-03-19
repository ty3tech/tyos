/*
 * (C) Copyright 2021 Larry Milne (https://www.larrycloud.ca)
 *
 * This code is distributed on "AS IS" BASIS,
 * WITHOUT WARRANTINES OR CONDITIONS OF ANY KIND.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * @author: qawse3dr a.k.a Larry Milne
 */

#include "t3/mcp3200.h"


float mcp3200_read_singlef(mcp3200_t *self, int channel) {
    return (float)mcp3200_read_single(self, channel) / MCP3200_MAX_SAMPLE_VALUE;
}

uint16_t mcp3200_read_single(mcp3200_t *self, int channel) {
    if (self->channels == MCP3202) {
        // the first byte transmitted to the A/D converter contains seven leading zeros before the start bit
        self->buf[0] = 0b00000001;
        self->buf[1] = MCP3200_MODE_SGL | MCP3200_MSBF; // must be MSBF on pico?
        if (channel > 0) {
            // set channel to 1 for any non-zero channel
            self->buf[1] |= 1 << 6;
        }
    }
    
    output_pin_set_active(self->cs, true);

    int result = spi_write_read_blocking(self->spi, self->buf, self->buf, MCP3200_BUFFER_SIZE);
    if (result != MCP3200_BUFFER_SIZE) {
        raise_error_msgf("read/write %i bytes instead of %i", result, MCP3200_BUFFER_SIZE);
    }

    output_pin_set_active(self->cs, false);

    return ((self->buf[1] & 0b00001111) << 8) | self->buf[2];
}

int mcp3200_readf(mcp3200_t *self, int channel, float *buf, uint32_t len, uint32_t start) {
    int read = 0;
    for (int i = 0; i < len; i++) {
        buf[start + i] = mcp3200_read_singlef(self, channel);
        read++;
    }
    return read;
}

int mcp3200_read(mcp3200_t *self, int channel, uint16_t *buf, uint32_t len, uint32_t start) {
    int read = 0;
    for (int i = 0; i < len; i++) {
        buf[start + i] = mcp3200_read_single(self, channel);
        read++;
    }
    return read;
}

mcp3200_t *mcp3200_create_spi(mcp3200_channels_t model, spi_inst_t *spi, pin_number_t cs, uint baudrate) {
    mcp3200_t* self = talloc(sizeof(mcp3200_t));
    return mcp3200_init_spi(self, model, spi, cs, baudrate);
}

mcp3200_t *mcp3200_create(mcp3200_channels_t model, pin_number_t sck, pin_number_t mosi, pin_number_t miso, pin_number_t cs, uint baudrate) {
    return mcp3200_create_spi(model, spi_inst_create(sck, mosi, miso, cs), cs, baudrate);
}

mcp3200_t *mcp3200_init_spi(mcp3200_t* self, mcp3200_channels_t model, spi_inst_t *spi, pin_number_t cs, uint baudrate) {
    // Init pins
    self->spi = spi;
    // toggle cs high/low to ensure chip is ready 
    self->cs = output_pin_create(cs, false, true);
    self->channels = model;
    output_pin_set_active(self->cs, false);

    // set reading function
    // self->read = mcp3200_read_single;

    spi_init(self->spi, baudrate);
    spi_set_format(self->spi, 8, 0, 0, SPI_MSB_FIRST); // necessary?

    return self;
}

mcp3200_t *mcp3200_init(mcp3200_t* self, mcp3200_channels_t model, pin_number_t sck, pin_number_t mosi, pin_number_t miso, pin_number_t cs, uint baudrate) {
    return mcp3200_init_spi(self, model, spi_inst_create(sck, mosi, miso, cs), cs, baudrate);
}


uint mcp3200_get_max_baud_rate(float vcc) {
    if (vcc > MCP3200_MAX_VCC || vcc < MCP3200_MIN_VCC) {
        raise_error_msgf("invalid vcc, must be between %f and %f", MCP3200_MIN_VCC, MCP3200_MAX_VCC);
        return 0;
    }

    float vccp = (vcc - MCP3200_MIN_VCC) / (MCP3200_MAX_VCC - MCP3200_MIN_VCC);
    return (uint)(MCP3200_MAX_SAMPLE_RATE_2_7V + ((MCP3200_MAX_SAMPLE_RATE_5V - MCP3200_MAX_SAMPLE_RATE_2_7V) * vccp));
}

void mcp3200_dispose(mcp3200_t **mcp3008) {
    if (mcp3008 && *mcp3008) {
        spi_deinit((*mcp3008)->spi);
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