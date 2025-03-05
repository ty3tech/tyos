
#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/adc.h"
#include "t3/io/spi.h"



#if OS_CAPS(IC_MCP32xx)

#define MCP32xx_MAX_VCC 5.5
#define MCP32xx_MIN_VCC 2.7
#define MCP32xx_MAX_SAMPLE_RATE_5V 100000
#define MCP32xx_MAX_SAMPLE_RATE_2_7V 50000
#define MCP32xx_MIN_SAMPLE_RATE 10000
#define MCP32xx_MSBF 0b00100000
#define MCP32xx_BUFFER_SIZE 3
#define MCP32xx_BIT_RES 12
#define MCP32xx_MAX_SAMPLE_VALUE 0xfff

typedef enum {
    MCP3202 = 2,
    MCP3204 = 4,
    MCP3208 = 8,
} mcp32xx_channels_t;

typedef enum {
    MCP32xx_MODE_SGL = 0b10000000,
    MCP32xx_MODE_DIFF = 0,
} mcp32xx_modes_t;

typedef enum {
    MCP32xx_DIFF_POL_POS_NEG,
    MCP32xx_DIFF_POL_NEG_POS,
} mcp32xx_diff_polarities_t;



typedef struct {
    // TODO: differential mode
    // spi_bus_t* spi;
    mcp32xx_channels_t channels;
    mcp32xx_modes_t mode;
    mcp32xx_diff_polarities_t polarity;
    uint8_t buf[MCP32xx_BUFFER_SIZE];
    serial_interface_t *interface;
    adc_ctrl_t adc_ctrl;
} mcp32xx_t;

typedef struct {
    mcp32xx_channels_t channels;
    mcp32xx_modes_t mode;
    mcp32xx_diff_polarities_t polarity;
    float vref;
    adc_ctrl_config_t adc_ctrl_config;
} mcp32xx_config_t;

#define MCP32xx_CONFIG_DEFAULT \
    .channels = MCP3202, \
    .mode = MCP32xx_MODE_SGL, \
    .polarity = MCP32xx_DIFF_POL_POS_NEG, \
    .vref = 3.3, \
    .adc_ctrl_config = ADC_CTRL_CONFIG()
#define MCP32xx_CONFIG(...) CONFIG(mcp32xx_config_t, MCP32xx_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


// mcp32xx_t *mcp32xx_create_spi(mcp32xx_channels_t model, spi_bus_t *spi);
// mcp32xx_t *mcp32xx_init_spi(mcp32xx_t* self, mcp32xx_channels_t model, spi_bus_t *spi);
mcp32xx_t *mcp32xx_create(mcp32xx_channels_t model, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, baudrate_t baudrate);
code_t mcp32xx_init(mcp32xx_t *self, serial_interface_t *interface, mcp32xx_config_t *config);
float mcp32xx_read_singlef(mcp32xx_t *self, uint8_t channel);
uint16_t mcp32xx_read_single(mcp32xx_t *self, uint8_t channel);
int32_t mcp32xx_readf(mcp32xx_t *self, uint8_t channel, float *buf, uint32_t len, uint32_t start);
int32_t mcp32xx_read(mcp32xx_t *self, uint8_t channel, uint16_t *buf, uint32_t len, uint32_t start);
uint32_t mcp32xx_get_max_baud_rate(float vref);
void mcp32xx_dispose(mcp32xx_t *self);

#if OS_CAPS(IO_SPI)
void mcp32xx_get_spi_config(mcp32xx_t *self, serial_config_t *config);
#endif

input_adc_t *mcp32xx_get_pin(mcp32xx_t *self, pin_req_t channel);

#endif