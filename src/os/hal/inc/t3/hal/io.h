#pragma once

#include "t3/hal/core.h"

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

typedef enum {
    GPIO_LEVEL_LOW = 0x1u,
    GPIO_LEVEL_HIGH = 0x2u,
    GPIO_EDGE_FALL = 0x4u,
    GPIO_EDGE_RISE = 0x8u,
} io_event_t;

// TODO: differentiate between optional and required pins in functions?
// TODO: rename to pin_num_t 
#ifdef STM32
typedef unsigned char pin_number_t;
#else
typedef int32_t pin_number_t;
#endif
typedef int32_t pin_opt_t;
typedef uint32_t pin_req_t;
typedef unsigned char inst_num_t;

typedef uint32_t adc_channel_t;

static const pin_number_t IO_PIN_NULL = -1;

typedef struct __io_pin {
    void *parent;
    pin_number_t pin_num;
    bool active_high;
    bool last_value;
    io_dir_t dir;
    io_pull_t pull;
    struct __io_pin *(*output_mode)(struct __io_pin *self, bool active_high, bool init_value);
    struct __io_pin *(*input_mode)(struct __io_pin *self, bool active_high, io_pull_t pull);
    prop(bool, __io_pin, is_active);
    prop(bool, __io_pin, value);
} io_pin_t;

typedef struct __input_adc {
    void *parent;
    adc_channel_t channel;
    float (*get_value)(void*);
    float last_value;
} input_adc_t;

typedef void(*io_event_handler_d)(pin_number_t pin_num, io_event_t event_mask);

#ifdef HAL_CAPS_GPIO

extern void hal_io_pin_init(struct __io_pin *pin);
extern void hal_io_pin_write(pin_number_t pin_num, bool value);
extern bool hal_io_pin_read(pin_number_t pin_num);
// extern void hal_io_pin_config(pin_number_t pin_num, io_dir_t dir, io_pull_t pull, bool value);
extern void hal_io_pin_set_dir(pin_number_t pin_num, io_dir_t dir);
extern void hal_io_pin_set_pull(pin_number_t pin_num, io_pull_t pull);
extern void hal_io_pin_deinit(pin_number_t pin_num);

#ifdef HAL_CAPS_IRQ
extern void hal_io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
extern void hal_io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);
#endif

#endif

#ifdef HAL_CAPS_ADC

extern void hal_adc_init(adc_channel_t channel);
extern float hal_adc_readf(adc_channel_t channel);
extern uint32_t hal_adc_calc_clock_div(uint32_t sample_rate);
extern void hal_adc_deinit(adc_channel_t channel);

#endif