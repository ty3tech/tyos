#pragma once

#include "t3/hal/core.h"
#include "t3/hal/claims.h"
#include "t3/hal/irq.h"


typedef struct __gpio_ctrl gpio_ctrl_t;
typedef struct __io_pin io_pin_t;



typedef enum {
    IO_PULL_UP = 1,
    IO_PULL_DOWN = -1,
    IO_PULL_FLOAT = 0,
    IO_PULL_BOTH = 2,
    IO_PULL_NONE = -2,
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
    IO_DIR_ANY = 2,
} io_dir_t;

// TODO: open-drain mode? part of io_dir? separate option?

typedef enum {
    IO_PIN_ACTIVE_LOW = 0,
    IO_PIN_ACTIVE_HIGH = 1,
} io_pin_active_mode_t;

// typedef enum {
//     GPIO_LEVEL_LOW = 0x1u,
//     GPIO_LEVEL_HIGH = 0x2u,
//     GPIO_EDGE_FALL = 0x4u,
//     GPIO_EDGE_RISE = 0x8u,
// } io_event_t;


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

typedef struct {
    io_pin_t *pin;
    irq_event_type_t event_mask;
    // irq_flags_t event_mask;
} gpio_irq_event_args_t;

// TODO: differentiate between optional and required pins in functions?
// TODO: rename to pin_num_t 
#ifdef STM32
typedef unsigned char pin_number_t;
#else
typedef inst_num_t pin_number_t;
#endif
typedef int32_t pin_opt_t;
typedef uint32_t pin_req_t;

#define INVALID_INST_NUM 0xff

typedef enum {
    PIN_NUM_SCHEME_BOARD,
    PIN_NUM_SCHEME_CHIP,
    PIN_NUM_SCHEME_GPIO,
    // TODO: do we need BOARD_GPIO and CHIP_GPIO?
#if CFG_USR_SUPPORT_CUSTOM_PIN_NUM
    PIN_NUM_SCHEME_CUSTOM,
#endif
} pin_num_scheme_t;

// TODO: make this more configurable
#define PIN_NUM_SCHEME_DEFAULT PIN_NUM_SCHEME_BOARD

static const pin_number_t IO_PIN_NULL = -1;

typedef struct {
    inst_num_t board;
    inst_num_t chip;
    inst_num_t gpio;
#if CFG_USR_SUPPORT_CUSTOM_PIN_NUM
    inst_num_t custom;
#endif
} pin_nums_t;

typedef struct {
    pin_num_scheme_t scheme;
    inst_num_t num;
} pin_num_t;


typedef struct __gpio_ctrl {
    inst_num_t pin_cnt;
    struct __io_pin *pins;
    hw_claims_t claims;
    impl_t parent;
    float vref;
    struct __board *board;
} gpio_ctrl_t;

typedef enum {
    GPIO_CAPS_NONE = 0,
    GPIO_CAPS_INPUT = 0x1u,
    GPIO_CAPS_OUTPUT = 0x2u,
    GPIO_CAPS_PULL_UP = 0x4u,
    GPIO_CAPS_PULL_DOWN = 0x8u,
    GPIO_CAPS_PULL_FLOAT = 0x10u,
    GPIO_CAPS_DRIVE = 0x20u,
    GPIO_CAPS_FUNC = 0x40u,
    GPIO_CAPS_INPUT_OUTPUT = (GPIO_CAPS_INPUT | GPIO_CAPS_OUTPUT),
    GPIO_CAPS_PULL_UP_DOWN = (GPIO_CAPS_PULL_UP | GPIO_CAPS_PULL_DOWN),
    GPIO_CAPS_ALL = (GPIO_CAPS_INPUT | GPIO_CAPS_OUTPUT | GPIO_CAPS_PULL_UP | GPIO_CAPS_PULL_DOWN | GPIO_CAPS_PULL_FLOAT | GPIO_CAPS_DRIVE | GPIO_CAPS_FUNC),
} gpio_caps_t;

typedef struct __io_pin {
    // struct __board *board;
    // void *parent;
    struct __gpio_ctrl *gpio;
    // TODO: replace with inst_num
    inst_num_t pin_num;
    pin_nums_t pin_nums;
    gpio_caps_t caps;
    bool active_high;
    bool last_read_value;
    bool last_write_value;
    prop(io_dir_t, io_pin_t, dir);
    prop(io_pull_t, io_pin_t, pull);
    prop(io_drive_t, io_pin_t, drive);
    prop(io_pin_function_t, io_pin_t, func);
    prop(bool, io_pin_t, is_active);
    prop(bool, io_pin_t, value);
    prop(bool, io_pin_t, last_value);
    void(*dispose)(io_pin_t *self);
} io_pin_t;

typedef struct {
    gpio_ctrl_t *gpio;
    gpio_caps_t caps;
    bool active_high;
    bool (*get_value)(io_pin_t *pin);
    void (*set_value)(io_pin_t *pin, bool value);
    bool (*get_is_active)(io_pin_t *pin);
    void (*set_is_active)(io_pin_t *pin, bool is_active);
    io_dir_t (*get_dir)(io_pin_t *pin);
    void (*set_dir)(io_pin_t *pin, io_dir_t dir);
    io_pull_t (*get_pull)(io_pin_t *pin);
    void (*set_pull)(io_pin_t *pin, io_pull_t pull);
    io_drive_t (*get_drive)(io_pin_t *pin);
    void (*set_drive)(io_pin_t *pin, io_drive_t drive);
    io_pin_function_t (*get_func)(io_pin_t *pin);
    void (*set_func)(io_pin_t *pin, io_pin_function_t func);
    void (*dispose)(io_pin_t *self);
} io_pin_config_t;

#define IO_PIN_CONFIG_DEFAULT \
    .gpio = NULL, \
    .caps = GPIO_CAPS_NONE, \
    .active_high = false, \
    .get_value = NULL, \
    .get_is_active = NULL, \
    .get_dir = NULL, \
    .set_dir = NULL, \
    .get_pull = NULL, \
    .set_pull = NULL, \
    .get_drive = NULL, \
    .set_drive = NULL, \
    .get_func = NULL, \
    .set_func = NULL, \
    .dispose = NULL
#define IO_PIN_CONFIG(...) CONFIG(io_pin_config_t, IO_PIN_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef void(*io_event_handler_d)(pin_number_t pin_num, irq_event_type_t event_mask);

#if HAL_CAPS(GPIO)

// initialize any IO functionality such as UART/USB logging, stdio, etc.
// this is called from sys_init and should not make use of any higher level OS
// functionality such as memory allocation, logging, etc. as these subsystems may not
// be initialized yet. if IO initialization requires any of these subsystems, it should
// be done in a separate function that is called after the OS has been initialized.
// such as called from hal_sys_init().
extern code_t hal_io_init();

extern void hal_io_pin_init(io_pin_t *pin);
extern gpio_caps_t hal_io_get_pin_caps(pin_nums_t *pin_nums);
extern code_t hal_io_get_pin_nums(pin_nums_t *pin_nums, inst_num_t pin, pin_num_scheme_t scheme);
extern bool hal_io_pin_reserved(pin_nums_t *pins);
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

