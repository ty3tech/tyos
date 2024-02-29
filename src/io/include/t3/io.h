#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "t3/core.h"

typedef struct {
    uint pin;
    bool active_high;
} output_pin_t;

typedef struct {
    uint pin;
    bool active_high;
} input_pin_t;


output_pin_t *output_pin_create(uint pin, bool active_high, bool init_active);
bool output_pin_get_active(output_pin_t *output);
void output_pin_set_active(output_pin_t *output, bool is_active);
void output_pin_dispose(output_pin_t *output);

input_pin_t *input_pin_create(uint pin, bool active_high);
bool input_pin_get_active(input_pin_t *output);
void input_pin_dispose(input_pin_t *input);

void never_reset_pin_number(uint8_t pin_number);