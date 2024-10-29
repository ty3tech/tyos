#include "t3/esp32/core.h"
#include "t3/hal/io.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "soc/gpio_periph.h"
#include "soc/rtc_io_periph.h"
#include "soc/io_mux_reg.h"

// typedef enum {
//     GPIO_MODE_DISABLE = GPIO_MODE_DEF_DISABLE,                                                         /*!< GPIO mode : disable input and output             */
//     GPIO_MODE_INPUT = GPIO_MODE_DEF_INPUT,                                                             /*!< GPIO mode : input only                           */
//     GPIO_MODE_OUTPUT = GPIO_MODE_DEF_OUTPUT,                                                           /*!< GPIO mode : output only mode                     */
//     GPIO_MODE_OUTPUT_OD = ((GPIO_MODE_DEF_OUTPUT) | (GPIO_MODE_DEF_OD)),                               /*!< GPIO mode : output only with open-drain mode     */
//     GPIO_MODE_INPUT_OUTPUT_OD = ((GPIO_MODE_DEF_INPUT) | (GPIO_MODE_DEF_OUTPUT) | (GPIO_MODE_DEF_OD)), /*!< GPIO mode : output and input with open-drain mode*/
//     GPIO_MODE_INPUT_OUTPUT = ((GPIO_MODE_DEF_INPUT) | (GPIO_MODE_DEF_OUTPUT)),                         /*!< GPIO mode : output and input mode                */
// } gpio_mode_t;

// typedef enum {
//     GPIO_PULLUP_DISABLE = 0x0,     /*!< Disable GPIO pull-up resistor */
//     GPIO_PULLUP_ENABLE = 0x1,      /*!< Enable GPIO pull-up resistor */
// } gpio_pullup_t;

// typedef enum {
//     GPIO_PULLDOWN_DISABLE = 0x0,   /*!< Disable GPIO pull-down resistor */
//     GPIO_PULLDOWN_ENABLE = 0x1,    /*!< Enable GPIO pull-down resistor  */
// } gpio_pulldown_t;

// typedef enum {
//     GPIO_PULLUP_ONLY,               /*!< Pad pull up            */
//     GPIO_PULLDOWN_ONLY,             /*!< Pad pull down          */
//     GPIO_PULLUP_PULLDOWN,           /*!< Pad pull up + pull down*/
//     GPIO_FLOATING,                  /*!< Pad floating           */
// } gpio_pull_mode_t;

// typedef enum {
//     GPIO_DRIVE_CAP_0       = 0,    /*!< Pad drive capability: weak          */
//     GPIO_DRIVE_CAP_1       = 1,    /*!< Pad drive capability: stronger      */
//     GPIO_DRIVE_CAP_2       = 2,    /*!< Pad drive capability: medium */
//     GPIO_DRIVE_CAP_DEFAULT = 2,    /*!< Pad drive capability: medium */
//     GPIO_DRIVE_CAP_3       = 3,    /*!< Pad drive capability: strongest     */
//     GPIO_DRIVE_CAP_MAX,
// } gpio_drive_cap_t;

static gpio_drive_cap_t __convert_io_drive(io_drive_t drive) {
    switch (drive) {
        case IO_DRIVE_MIN:
            return GPIO_DRIVE_CAP_0;
        case IO_DRIVE_WEAK:
            return GPIO_DRIVE_CAP_1;
        case IO_DRIVE_MEDIUM:
        case IO_DRIVE_DEFAULT:
            return GPIO_DRIVE_CAP_2;
        case IO_DRIVE_STRONG:
            return GPIO_DRIVE_CAP_3;
        case IO_DRIVE_MAX:
            return GPIO_DRIVE_CAP_MAX;
        default:
            return GPIO_DRIVE_CAP_DEFAULT;
    }
}

static io_drive_t __convert_gpio_drive_strength(gpio_drive_cap_t drive) {
    switch (drive) {
        case GPIO_DRIVE_CAP_0:
            return IO_DRIVE_WEAK;
        case GPIO_DRIVE_CAP_1:
        case GPIO_DRIVE_CAP_DEFAULT:
            return IO_DRIVE_MEDIUM;
        case GPIO_DRIVE_CAP_3:
            return IO_DRIVE_STRONG;
        case GPIO_DRIVE_CAP_MAX:
            return IO_DRIVE_MAX;
        default:
            return IO_DRIVE_DEFAULT;
    }
}

static io_pull_t __convert_gpio_pull_mode(gpio_pull_mode_t pull_mode) {
    switch (pull_mode) {
        case GPIO_PULLUP_ONLY:
            return IO_PULL_UP;
        case GPIO_PULLDOWN_ONLY:
            return IO_PULL_DOWN;
        case GPIO_FLOATING:
            return IO_PULL_FLOAT;
        default:
            return IO_PULL_NONE;
    }
}

static gpio_pull_mode_t __convert_io_pull(io_pull_t pull) {
    switch (pull) {
        case IO_PULL_UP:
            return GPIO_PULLUP_ONLY;
        case IO_PULL_DOWN:
            return GPIO_PULLDOWN_ONLY;
        case IO_PULL_FLOAT:
            return GPIO_FLOATING;
        default:
            return GPIO_FLOATING;
    }
}

static io_dir_t __convert_gpio_dir(gpio_mode_t mode) {
    switch (mode) {
        case GPIO_MODE_INPUT:
            return IO_DIR_IN;
        case GPIO_MODE_OUTPUT:
            return IO_DIR_OUT;
        default:
            return IO_DIR_NONE;
    }
}

static gpio_mode_t __convert_io_dir(io_dir_t dir) {
    switch (dir) {
        case IO_DIR_IN:
            return GPIO_MODE_INPUT;
        case IO_DIR_OUT:
            return GPIO_MODE_OUTPUT;
        default:
            return GPIO_MODE_DISABLE;
    }
}


void hal_io_pin_init(io_pin_t *pin) {
    // gpio_config_t io_conf = {};
    // io_conf.pin_bit_mask = (1ULL << pin->pin_num);
    // io_conf.mode = GPIO_MODE_DISABLE;
    // io_conf.intr_type = GPIO_INTR_DISABLE;
    
    // try_raise(gpio_config(&io_conf));

    // TODO: necessary to reset pins on startup?
    // gpio_reset_pin(pin->pin_num);
}

bool hal_io_pin_reserved(pin_number_t pin_num) {
    // TODO: reserved pins per chip/board?
    return !has_flags(SOC_GPIO_VALID_GPIO_MASK, 1 << pin_num);
}

void hal_io_pin_write(pin_number_t pin_num, bool value) {
    try_raise(gpio_set_level(pin_num, value));
}

bool hal_io_pin_read(pin_number_t pin_num) {
    return gpio_get_level(pin_num);
}

// void hal_io_pin_config(pin_number_t pin_num, io_dir_t dir, io_pull_t pull, bool value);
io_dir_t hal_io_pin_get_dir(io_pin_t *pin) {
    bool ie = GET_PERI_REG_MASK(IO_MUX_GPIO0_REG + (pin->pin_num * 4), FUN_IE);

    // TODO: also supports in/out and open-drain?
    if (ie) {
        return __convert_gpio_dir(GPIO_MODE_INPUT);
    } else {
        return __convert_gpio_dir(GPIO_MODE_OUTPUT);
    }
}

void hal_io_pin_set_dir(io_pin_t *pin, io_dir_t dir) {
    gpio_set_direction(pin->pin_num, __convert_io_dir(dir));
}

#ifndef SOC_GPIO_SUPPORT_RTC_INDEPENDENT
#define SOC_GPIO_SUPPORT_RTC_INDEPENDENT 0
#endif

io_pull_t hal_io_pin_get_pull(io_pin_t *pin) {
    bool pu = false;
    bool pd = false;



    if (!rtc_gpio_is_valid_gpio(pin->pin_num) || SOC_GPIO_SUPPORT_RTC_INDEPENDENT) {
        pu = REG_GET_BIT(GPIO_PIN_MUX_REG[pin->pin_num], FUN_PU);
        pd = REG_GET_BIT(GPIO_PIN_MUX_REG[pin->pin_num], FUN_PD);
    } else {
#if SOC_RTCIO_INPUT_OUTPUT_SUPPORTED
        int rtcio_num = rtc_io_number_get(pin->pin_num);
        // rtc_io_desc[0]
        if (rtc_io_desc[rtcio_num].pulldown) {
            pu = GET_PERI_REG_MASK(rtc_io_desc[rtcio_num].reg, rtc_io_desc[rtcio_num].pullup);
            pd = GET_PERI_REG_MASK(rtc_io_desc[rtcio_num].reg, rtc_io_desc[rtcio_num].pulldown);
        }
#endif
    }
    
    if (pd && pu) {
        return IO_PULL_BOTH;
    } else if (pd) {
        return IO_PULL_DOWN;
    } else if (pu) {
        return IO_PULL_UP;
    } else {
        return IO_PULL_NONE;
    }
}

void hal_io_pin_set_pull(io_pin_t *pin, io_pull_t pull) {
    gpio_set_pull_mode(pin->pin_num, __convert_io_pull(pull));
}

io_pin_function_t hal_io_pin_get_func(io_pin_t *pin) {
    // TODO: implement... how to know the function of a pin?
    return IO_PIN_FUNC_UNKNOWN;
}

void hal_io_pin_set_func(io_pin_t *self, io_pin_function_t new_func) {
    // TODO: any setup needed?
}

io_drive_t hal_io_get_def_drive() {
    return __convert_gpio_drive_strength(GPIO_DRIVE_CAP_DEFAULT);
}

void hal_io_pin_set_drive(io_pin_t *self, io_drive_t drive) {
    gpio_set_drive_capability(self->pin_num, __convert_io_drive(drive));
}

io_drive_t hal_io_pin_get_drive(io_pin_t *self) {
    gpio_drive_cap_t drive;
    try_raise(gpio_get_drive_capability(self->pin_num, &drive));
    return __convert_gpio_drive_strength(drive);
}

void hal_io_pin_deinit(io_pin_t *pin) {
    // TODO: implement
    gpio_reset_pin(pin->pin_num);
}