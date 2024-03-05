#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "t3/core.h"

typedef int pin_number_t;
typedef int pin_opt_t;
typedef uint pin_req_t;

static const pin_number_t IO_PIN_NULL = -1;

typedef struct {
    pin_number_t pin;
    bool active_high;
} output_pin_t;

typedef struct {
    pin_number_t pin;
    bool active_high;
} input_pin_t;


spi_inst_t *spi_create_inst(pin_number_t clock, pin_number_t mosi, pin_number_t miso, pin_number_t cs);

output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active);
bool output_pin_get_active(output_pin_t *output);
void output_pin_set_active(output_pin_t *output, bool is_active);
void output_pin_dispose(output_pin_t *output);

input_pin_t *input_pin_create(pin_number_t pin, bool active_high);
bool input_pin_get_active(input_pin_t *output);
void input_pin_dispose(input_pin_t *input);

void never_reset_pin_number(uint8_t pin_number);