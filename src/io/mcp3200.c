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
    
    // Create Message always single mode
    // uint8_t buf_in[3] = {0, 0, 0};
    // uint8_t buf_out[3] = {0, 0, 0};

    // buf_out[0] = 0b00000001;
    // buf_out[1] = 0b10000000 | (channel << 4);

    // Start writing and read back info
    output_pin_set_active(self->cs, true);

    int result = spi_write_read_blocking(self->spi, self->buf, self->buf, MCP3200_BUFFER_SIZE);
    if (result != MCP3200_BUFFER_SIZE) {
        raise_error_msgf("read/write %i bytes instead of %i", result, MCP3200_BUFFER_SIZE);
    }

    // finish writing
    output_pin_set_active(self->cs, false);

    // return value
    return ((self->buf[1] & 0b00001111) << 8) | self->buf[2];
    // return ((buf_in[1] & 0x03) << 8) | buf_in[2];
}

mcp3200_t *mcp3200_create_spi(mcp3200_channels_t model, spi_inst_t *spi, pin_number_t cs, uint baudrate) {
    mcp3200_t* self = talloc(sizeof(mcp3200_t));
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

static float _mcp3200_pin_get_value(void *caller) {
    input_adc_t *input = (input_adc_t*)caller;
    mcp3200_t *self = (mcp3200_t*)input->parent;
    input->last_value = (float)mcp3200_read_single(self, input->channel) / UINT16_MAX;
    return input->last_value;
}

mcp3200_t *mcp3200_create(mcp3200_channels_t model, pin_number_t sck, pin_number_t mosi, pin_number_t miso, pin_number_t cs, uint baudrate) {
    return mcp3200_create_spi(model, spi_create_inst(sck, mosi, miso, cs), cs, baudrate);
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