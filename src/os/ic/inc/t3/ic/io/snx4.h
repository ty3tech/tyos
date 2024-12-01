#pragma once


#include "t3/hal/io.h"


#if OS_CAPS(IC_SNx4)


struct __snx4165;
struct __snx4595;

#define SNx4_PIN_CNT 8

typedef uint8_t snx4_chain_len_t;

// TODO: replace per-ic mode with this general mode?
// TODO: is snx4 the most appropriate prefix for these? or something geared toward shift registers?
typedef enum {
    SNx4_MODE_UNKNOWN,
    SNx4_MODE_PINS,
    SNx4_MODE_SPI,
    SNx4_MODE_PIO,
} snx4_mode_t;


typedef struct {
    struct __snx4165 *snx4165;
    struct __snx4595 *snx4595;
    gpio_ctrl_t gpio;
} snx4_gpio_t;


snx4_gpio_t *snx4_gpio_create(gpio_ctrl_t *self, struct __snx4165 *snx4165, struct __snx4595 *snx4595, io_pin_t *pins);
code_t snx4_gpio_init(snx4_gpio_t *snx4, io_pin_t *pins);

code_t snx4_pin_init(io_pin_t *pin, pin_number_t pin_num, bool active_high);

#endif