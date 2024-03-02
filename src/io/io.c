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

static bool pin_is_disposed(pin_number_t pin) {
    return pin == IO_NULL_PIN;
}

output_pin_t *output_pin_create(pin_number_t pin, bool active_high, bool init_active) {
    if (pin == IO_NULL_PIN) {
        return (output_pin_t *)NULL;
    }

    output_pin_t *output = malloc(sizeof(output_pin_t)); 
    output->pin = pin;
    output->active_high = active_high;

    gpio_init(pin);
    gpio_set_dir(pin, true);
    output_pin_set_active(output, init_active);

    return output;
}

input_pin_t *input_pin_create(pin_number_t pin, bool active_high) {
    input_pin_t *input = malloc(sizeof(input_pin_t)); 
    input->pin = pin;
    input->active_high = active_high;

    gpio_init(pin);
    gpio_set_dir(pin, false);

    return input;
}

bool output_pin_get_active(output_pin_t *output) {
    if (output->active_high) {
        return gpio_get(output->pin);
    } else {
        return !gpio_get(output->pin);
    }
}

void output_pin_set_active(output_pin_t *output, bool is_active) {
    if (output->active_high) {
        gpio_put(output->pin, is_active);
    } else {
        gpio_put(output->pin, !is_active);
    }
}

bool input_pin_get_active(input_pin_t *input) {
    if (input->active_high) {
        return gpio_get(input->pin);
    } else {
        return !gpio_get(input->pin);
    }
}

void never_reset_pin_number(uint8_t pin_number) {
    if (pin_number >= NUM_BANK0_GPIOS) {
        return;
    }

    never_reset_pins |= 1 << pin_number;
}

void output_pin_dispose(output_pin_t *output) {
    if (output != NULL && !pin_is_disposed(output->pin)) {
        gpio_deinit(output->pin);
        output->pin = IO_NULL_PIN;
        free(output);
    }
}

void input_pin_dispose(input_pin_t *input) {
    if (input != NULL && !pin_is_disposed(input->pin)) {
        gpio_deinit(input->pin);
        input->pin = IO_NULL_PIN;
        free(input);
    }
}