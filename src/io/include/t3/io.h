#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "t3/core.h"

typedef struct {
    uint pin;
    bool active_high;
} output_pin_t;


output_pin_t output_pin_create(uint pin, bool active_high);
void never_reset_pin_number(uint8_t pin_number);