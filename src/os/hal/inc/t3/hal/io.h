#pragma once

#include "t3/hal/core.h"

typedef enum {
    BIT_ORDER_LSB = 0,
    BIT_ORDER_MSB = 1,
} bit_order_t;

typedef enum {
    BYTE_ORDER_LSB = 0,
    BYTE_ORDER_MSB = 1,
} byte_order_t;

typedef enum {
    IO_PULL_UP = 1,
    IO_PULL_DOWN = -1,
    IO_PULL_FLOAT = 0,
    IO_PULL_NONE = -10,
} io_pull_t;

typedef enum {
    IO_DRIVE_DEFAULT,
    IO_DRIVE_MIN,
    IO_DRIVE_WEAK,
    IO_DRIVE_MEDIUM,
    IO_DRIVE_STRONG,
    IO_DRIVE_MAX,
} io_drive_t;

typedef enum {
    IO_DIR_IN = -1,
    IO_DIR_OUT = 1,
    IO_DIR_NONE = 0,
} io_dir_t;

typedef enum {
    IO_PIN_ACTIVE_LOW = 0,
    IO_PIN_ACTIVE_HIGH = 1,
} io_pin_active_mode_t;

typedef enum {
    GPIO_LEVEL_LOW = 0x1u,
    GPIO_LEVEL_HIGH = 0x2u,
    GPIO_EDGE_FALL = 0x4u,
    GPIO_EDGE_RISE = 0x8u,
} io_event_t;


// RP2040 specific
// enum gpio_function {
//     GPIO_FUNC_XIP = 0,
//     GPIO_FUNC_SPI = 1,
//     GPIO_FUNC_UART = 2,
//     GPIO_FUNC_I2C = 3,
//     GPIO_FUNC_PWM = 4,
//     GPIO_FUNC_SIO = 5,
//     GPIO_FUNC_PIO0 = 6,
//     GPIO_FUNC_PIO1 = 7,
//     GPIO_FUNC_GPCK = 8,
//     GPIO_FUNC_USB = 9,
//     GPIO_FUNC_NULL = 0x1f,
// };

typedef enum {
    IO_PIN_FUNC_DEFAULT,
    IO_PIN_FUNC_UART,
    IO_PIN_FUNC_SPI,
    IO_PIN_FUNC_I2C,
    IO_PIN_FUNC_PWM,
    IO_PIN_FUNC_GPIO,
    IO_PIN_FUNC_PIO,
    IO_PIN_FUNC_CLK,
    IO_PIN_FUNC_USB,
    IO_PIN_FUNC_ADC,
    IO_PIN_FUNC_DAC,
    IO_PIN_FUNC_UNKNOWN,
} io_pin_function_t;

// TODO: differentiate between optional and required pins in functions?
// TODO: rename to pin_num_t 
#ifdef STM32
typedef unsigned char pin_number_t;
#else
typedef int32_t pin_number_t;
#endif
typedef int32_t pin_opt_t;
typedef uint32_t pin_req_t;

#define INVALID_INST_NUM 0xff


static const pin_number_t IO_PIN_NULL = -1;

typedef struct __io_pin {
    struct __board *board;
    void *parent;
    pin_number_t pin_num;
    bool active_high;
    bool last_value;
    // TODO: make props for other fields (dir, pull, func, etc)
    prop(io_dir_t, __io_pin, dir);
    // io_dir_t dir;
    prop(io_pull_t, __io_pin, pull);
    // io_pull_t pull;
    prop(io_drive_t, __io_pin, drive);
    prop(io_pin_function_t, __io_pin, func);
    // io_pin_function_t func;
    // code_t(*output_mode)(struct __io_pin *self, bool active_high, bool init_value);
    // code_t(*input_mode)(struct __io_pin *self, bool active_high, io_pull_t pull);
    prop(bool, __io_pin, is_active);
    prop(bool, __io_pin, value);
} io_pin_t;

typedef void(*io_event_handler_d)(pin_number_t pin_num, io_event_t event_mask);

#ifdef HAL_CAPS_GPIO

extern void hal_io_pin_init(io_pin_t *pin);
extern bool hal_io_pin_reserved(pin_number_t pin_num);
extern void hal_io_pin_write(pin_number_t pin_num, bool value);
extern bool hal_io_pin_read(pin_number_t pin_num);
// extern void hal_io_pin_config(pin_number_t pin_num, io_dir_t dir, io_pull_t pull, bool value);
extern io_dir_t hal_io_pin_get_dir(io_pin_t *pin);
extern void hal_io_pin_set_dir(io_pin_t *pin, io_dir_t dir);
extern io_pull_t hal_io_pin_get_pull(io_pin_t *pin);
extern void hal_io_pin_set_pull(io_pin_t *pin, io_pull_t pull);
extern io_pin_function_t hal_io_pin_get_func(io_pin_t *pin);
extern void hal_io_pin_set_func(io_pin_t *self, io_pin_function_t new_func);
extern io_drive_t hal_io_get_def_drive();
extern void hal_io_pin_set_drive(io_pin_t *self, io_drive_t drive);
extern io_drive_t hal_io_pin_get_drive(io_pin_t *self);
extern void hal_io_pin_deinit(io_pin_t *pin);



#endif

