#pragma once


#include "t3/hal/io.h"


#if OS_CAPS_OR(IC_SNx4165, IC_SNx4595)


#if OS_CAPS(IC_SNx4165)
typedef struct __snx4165 snx4165_t;
#endif
#if OS_CAPS(IC_SNx4595)
typedef struct __snx4595 snx4595_t;
#endif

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
#if OS_CAPS(IC_SNx4165)
    struct __snx4165 *snx4165;
#endif
#if OS_CAPS(IC_SNx4595)
    struct __snx4595 *snx4595;
#endif
    gpio_ctrl_t gpio;
} snx4_gpio_t;

#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
snx4_gpio_t *snx4_gpio_create(struct __snx4165 *snx4165, struct __snx4595 *snx4595, io_pin_t *pins);
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4165 *snx4165, struct __snx4595 *snx4595, io_pin_t *pins);
#elif OS_CAPS(IC_SNx4595)
snx4_gpio_t *snx4_gpio_create(struct __snx4595 *snx4595, io_pin_t *pins);
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4595 *snx4595, io_pin_t *pins);
#elif OS_CAPS(IC_SNx4165)
snx4_gpio_t *snx4_gpio_create(struct __snx4165 *snx4165, io_pin_t *pins);
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4165 *snx4165, io_pin_t *pins);
#else
#error "SNx4 requires at least one shift register to be initialized"
#endif

code_t snx4_pin_init(snx4_gpio_t *snx4, io_pin_t *pin, pin_number_t pin_num, bool active_high);

#if OS_CAPS(IC_SNx4595)
code_t snx4_gpio_set_595(snx4_gpio_t *snx4, struct __snx4595 *snx4595);
#endif
#if OS_CAPS(IC_SNx4165)
code_t snx4_gpio_set_165(snx4_gpio_t *snx4, struct __snx4165 *snx4165);
#endif

#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
code_t snx4_validate_pin_sync(snx4_gpio_t *self, bool validate_read_pins, bool validate_write_pins);
#else
code_t snx4_validate_pin_sync(snx4_gpio_t *self);
#endif

#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
code_t snx4_print_values(snx4_gpio_t *self, bool print_pin_values, bool print_reg_values, 
    bool print_read, bool print_write);
#else
code_t snx4_print_values(snx4_gpio_t *self, bool print_pin_values, bool print_reg_values);
#endif

#endif