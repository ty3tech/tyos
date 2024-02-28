#include <stdlib.h>
#include "pico/stdlib.h"
#include "t3/io.h"

static uint32_t never_reset_pins;

static void output_pin_off(output_pin_t *output) {
    gpio_put(output->pin, !output->active_high);
}

static void output_pin_on(output_pin_t *output) {
    gpio_put(output->pin, output->active_high);
}

output_pin_t output_pin_create(uint pin, bool active_high) {
    output_pin_t output = { 
        .pin = pin, 
        .active_high = active_high,
    };

    return output;
}

void never_reset_pin_number(uint8_t pin_number) {
    if (pin_number >= NUM_BANK0_GPIOS) {
        return;
    }

    never_reset_pins |= 1 << pin_number;
}