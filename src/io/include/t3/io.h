#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "t3/core.h"


#define ADC_BASE_CLOCK 48000000

typedef enum {
    BIT_ORDER_MSB = 1,
    BIT_ORDER_LSB = 2,
} bit_order_t;

typedef enum {
    BYTE_ORDER_MSB = 1,
    BYTE_ORDER_LSB = 2,
} byte_order_t;

typedef enum {
    IO_PULL_UP = 1,
    IO_PULL_DOWN = -1,
    IO_PULL_FLOAT = 0,
} io_pull_t;

typedef enum {
    IO_DIR_IN = -1,
    IO_DIR_OUT = 1,
    IO_DIR_NONE = 0,
} io_dir_t;

// TODO: differentiate between optional and required pins in functions?
typedef int pin_number_t;
typedef int pin_opt_t;
typedef uint pin_req_t;

typedef uint adc_channel_t;

static const pin_number_t IO_PIN_NULL = -1;

// typedef float (*adc_get_value(input_adc_t*));

typedef struct {
    pin_number_t pin;
    bool active_high;
    void (*set_value)(void *pin, bool value);
} output_pin_t;

typedef struct {
    pin_number_t pin;
    bool active_high;
    bool (*get_value)(void *pin);
} input_pin_t;

typedef struct __io_pin {
    void *parent;
    pin_number_t pin_num;
    bool active_high;
    io_dir_t dir;
    io_pull_t pull;
    struct __io_pin *(*output_mode)(struct __io_pin *self, bool init_value);
    struct __io_pin *(*input_mode)(struct __io_pin *self, io_pull_t io_pull_t);
    prop(bool, __io_pin, is_active);
    prop(bool, __io_pin, value);
} io_pin_t;

typedef struct {
    void *parent;
    adc_channel_t channel;
    float (*get_value)(void*);
    float last_value;
} input_adc_t;


typedef struct {
    uint8_t io_pin_cnt;
    uint8_t adc_pin_cnt;
    uint8_t dac_pin_cnt;
    uint8_t spi_bus_cnt;
    uint8_t i2c_bus_cnt;
    io_pin_t **gpio;
} board_t;

typedef struct __led {
    io_pin_t *pin;
    prop(bool, __led, is_active);
} led_t;


//**** BUS FUNCTIONS ****//
spi_inst_t *spi_inst_create(pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs);
spi_inst_t *spi_inst_init(spi_inst_t *self, pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs);

//**** PIN FUNCTIONS ****//
void never_reset_pin_number(uint8_t pin_number);

//**** OUTPUT PIN ****//
output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active);
output_pin_t *output_pin_init(output_pin_t *self, pin_number_t pin, bool active_high, bool init_active);
bool output_pin_get_active(output_pin_t *output);
bool output_pin_get_value(output_pin_t *output);
void output_pin_set_value(output_pin_t *output, bool value);
void output_pin_set_active(output_pin_t *output, bool is_active);
void output_pin_dispose(output_pin_t *output);

//**** INPUT PIN ****//
input_pin_t *input_pin_create(pin_number_t pin, bool active_high);
input_pin_t *input_pin_init(input_pin_t *self, pin_number_t pin, bool active_high);
bool input_pin_get_value(input_pin_t *output);
bool input_pin_get_active(input_pin_t *output);
void input_pin_dispose(input_pin_t *input);

//**** IO PIN ****//
io_pin_t *io_pin_create(void *parent, pin_number_t pin_num, bool active_high);
io_pin_t *io_pin_init(io_pin_t *self, void *parent, pin_number_t pin_num, bool active_high);
io_pin_t * io_pin_output(io_pin_t *self, bool init_value);
io_pin_t * io_pin_input(io_pin_t *self, int8_t pull);

/**** ADC FUNCTIONS ****/
input_adc_t *input_adc_create(adc_channel_t ch);
input_adc_t *input_adc_init(input_adc_t *self, adc_channel_t ch);
float input_adc_get_value(input_adc_t *self);
void input_adc_dispose(input_adc_t **self);
uint32_t adc_calc_clock_div(uint32_t sample_rate);

//**** LED ****//
void led_toggle(led_t *self);
led_t *led_init(led_t *self, io_pin_t *pin, bool init_active);

//**** BOARD ****//
io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);
