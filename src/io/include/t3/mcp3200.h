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

// This code was adapted from python to C from
// http://blog.rareschool.com/2021/02/raspberry-pi-pico-project-2-mcp3008.html

#pragma once

#include "hardware/spi.h"
#include "t3/core.h"
#include "t3/io.h"

#define MCP3200_MAX_VCC 5.5
#define MCP3200_MIN_VCC 2.7
#define MCP3200_MAX_SAMPLE_RATE_5V 100000
#define MCP3200_MAX_SAMPLE_RATE_2_7V 50000
#define MCP3200_MIN_SAMPLE_RATE 10000
#define MCP3200_MSBF 0b00100000
#define MCP3200_BUFFER_SIZE 3
#define MCP3200_BIT_RES 12
#define MCP3200_MAX_SAMPLE_VALUE 0xfff

typedef enum {
    MCP3202 = 2,
    MCP3204 = 4,
    MCP3208 = 8,
} mcp3200_channels_t;

typedef enum {
    MCP3200_MODE_SGL = 0b10000000,
    MCP3200_MODE_DIFF = 0,
} mcp3200_modes_t;

typedef enum {
    MCP3200_DIFF_POL_POS_NEG,
    MCP3200_DIFF_POL_NEG_POS,
} mcp3200_diff_polarities_t;

typedef struct {
    // Can't do differential cause I don't need that and don't know how
    spi_inst_t* spi;
    output_pin_t *cs;
    mcp3200_channels_t channels;
    uint8_t buf[MCP3200_BUFFER_SIZE];
} mcp3200_t;


mcp3200_t *mcp3200_create_spi(mcp3200_channels_t model, spi_inst_t *spi, pin_number_t cs, uint baudrate);
mcp3200_t *mcp3200_create(mcp3200_channels_t model, pin_number_t sck, pin_number_t mosi, pin_number_t miso, pin_number_t cs, uint baudrate);
mcp3200_t *mcp3200_init_spi(mcp3200_t* self, mcp3200_channels_t model, spi_inst_t *spi, pin_number_t cs, uint baudrate);
mcp3200_t *mcp3200_init(mcp3200_t *self, mcp3200_channels_t model, pin_number_t sck, pin_number_t mosi, pin_number_t miso, pin_number_t cs, uint baudrate);
float mcp3200_read_singlef(mcp3200_t *self, int channel);
uint16_t mcp3200_read_single(mcp3200_t *self, int channel);
int mcp3200_readf(mcp3200_t *self, int channel, float *buf, uint32_t len, uint32_t start);
int mcp3200_read(mcp3200_t *self, int channel, uint16_t *buf, uint32_t len, uint32_t start);
uint mcp3200_get_max_baud_rate(float vcc);
void mcp3200_dispose(mcp3200_t **mcp3008);

input_adc_t *mcp3200_get_pin(mcp3200_t *self, pin_req_t channel);
