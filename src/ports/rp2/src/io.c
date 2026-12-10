#include "t3/rp2/io.h"
#include "t3/io/irq.h"
#include "t3/sys/kernel.h"
#include "t3/core/log.h"


#if OS_CAPS(IO_GPIO)



#ifndef CFG_IO_INIT_UART_PINS
#define CFG_IO_INIT_UART_PINS 1
#endif


static bool __io_dir_convert(io_dir_t io_dir) {
    return io_dir == IO_DIR_OUT;
}

// 1 for out, 0 for in
static io_dir_t __gpio_dir_convert(uint dir) {
    if (dir == 1) {
        return IO_DIR_OUT;
    } else if (dir == 0) {
        return IO_DIR_IN;
    } else {
        // unknown state, raise here?
        return IO_DIR_NONE;
    }
}

static io_dir_t __pico_dir_convert(bool pico_dir) {
    return pico_dir ? IO_DIR_OUT : IO_DIR_IN;
}

static bool __dir_matches(int8_t pico_dir, io_dir_t io_dir) {
    if (pico_dir == GPIO_OUT) {
        return io_dir == IO_DIR_OUT;
    } else if (pico_dir == GPIO_IN) {
        return io_dir == IO_DIR_IN;
    } else {
        // unknown state, raise here?
        return false;
    }
}

static gpio_function_t __convert_io_pin_function(io_pin_function_t pin_fx) {
    switch (pin_fx) {
        case IO_PIN_FUNC_UART:
            return GPIO_FUNC_UART;
        case IO_PIN_FUNC_SPI:
            return GPIO_FUNC_SPI;
        case IO_PIN_FUNC_I2C:
            return GPIO_FUNC_I2C;
        case IO_PIN_FUNC_PWM:
            return GPIO_FUNC_PWM;
        case IO_PIN_FUNC_GPIO:
        case IO_PIN_FUNC_ADC:
            return GPIO_FUNC_SIO;
        case IO_PIN_FUNC_PIO:
            return GPIO_FUNC_PIO0;
        case IO_PIN_FUNC_CLK:
            return GPIO_FUNC_GPCK;
        case IO_PIN_FUNC_USB:
            return GPIO_FUNC_USB;
        case IO_PIN_FUNC_DEFAULT:
            return GPIO_FUNC_NULL;
        default:
            error(CODE_INVALID_PARAM, "io_pin_function %i not supported on RP2040", pin_fx);
            return GPIO_FUNC_NULL;
    }
}

// enum gpio_drive_strength {
//     GPIO_DRIVE_STRENGTH_2MA = 0, ///< 2 mA nominal drive strength
//     GPIO_DRIVE_STRENGTH_4MA = 1, ///< 4 mA nominal drive strength
//     GPIO_DRIVE_STRENGTH_8MA = 2, ///< 8 mA nominal drive strength
//     GPIO_DRIVE_STRENGTH_12MA = 3 ///< 12 mA nominal drive strength
// };
// rp2040 default drive_strength is 4mA
enum gpio_drive_strength __convert_io_drive(io_drive_t drive) {
    switch (drive) {
        case IO_DRIVE_MIN:
        case IO_DRIVE_WEAK:
            return GPIO_DRIVE_STRENGTH_2MA;
        case IO_DRIVE_MEDIUM:
        case IO_DRIVE_DEFAULT:
            return GPIO_DRIVE_STRENGTH_4MA;
        case IO_DRIVE_STRONG:
            return GPIO_DRIVE_STRENGTH_8MA;
        case IO_DRIVE_MAX:
            return GPIO_DRIVE_STRENGTH_12MA;
        default:
            return GPIO_DRIVE_STRENGTH_2MA;
    }
}

io_drive_t __convert_gpio_drive_strength(enum gpio_drive_strength drive) {
    switch (drive) {
        case GPIO_DRIVE_STRENGTH_2MA:
            return IO_DRIVE_MIN;
        case GPIO_DRIVE_STRENGTH_4MA:
            return IO_DRIVE_MEDIUM;
        case GPIO_DRIVE_STRENGTH_8MA:
            return IO_DRIVE_STRONG;
        case GPIO_DRIVE_STRENGTH_12MA:
            return IO_DRIVE_MAX;
        default:
            return IO_DRIVE_DEFAULT;
    }
}

io_pin_function_t __convert_gpio_function(gpio_function_t gpio_fx) {
    switch (gpio_fx) {
        case GPIO_FUNC_UART:
            return IO_PIN_FUNC_UART;
        case GPIO_FUNC_SPI:
            return IO_PIN_FUNC_SPI;
        case GPIO_FUNC_I2C:
            return IO_PIN_FUNC_I2C;
        case GPIO_FUNC_PWM:
            return IO_PIN_FUNC_PWM;
        case GPIO_FUNC_SIO:
            return IO_PIN_FUNC_GPIO;
        case GPIO_FUNC_PIO0:
            return IO_PIN_FUNC_PIO;
        case GPIO_FUNC_GPCK:
            return IO_PIN_FUNC_CLK;
        case GPIO_FUNC_USB:
            return IO_PIN_FUNC_USB;
        default:
            error(CODE_INVALID_PARAM, "gpio_function %i not supported on RP2040", gpio_fx);
            return IO_PIN_FUNC_UNKNOWN;
    }
}

gpio_caps_t hal_io_get_pin_caps(pin_nums_t *pin_nums) {
    if (!hal_io_pin_reserved(pin_nums)) {
        return GPIO_CAPS_ALL;
    } else {
        return GPIO_CAPS_NONE;
    }
}

code_t hal_io_get_pin_nums(pin_nums_t *pin_nums, inst_num_t pin, pin_num_scheme_t scheme) {
    // TODO: verify this is the same for rp2350
    if (scheme == PIN_NUM_SCHEME_BOARD) {
        pin_nums->board = pin;
        if (pin < 3) {
            pin_nums->gpio = pin - 1;
        } else if (pin < 8) {
            pin_nums->gpio = pin - 2;
        } else if (pin < 13) {
            pin_nums->gpio = pin - 3;
        } else if (pin < 18) {
            pin_nums->gpio = pin - 4;
        } else if (pin < 23) {
            pin_nums->gpio = pin - 5;
        } else if (pin < 28) {
            pin_nums->gpio = pin - 6;
        } else if (pin < 30) {
            pin_nums->gpio = pin - 7;
        } else if (pin < 33) {
            pin_nums->gpio = pin - 5;
        } else if (pin == 34) {
            pin_nums->gpio = pin - 6;
        } else {
            pin_nums->gpio = INST_NUM_INVALID;
            return error(CODE_INVALID_PARAM, "BOARD_PIN %i not supported on RP2040", pin);
        }
    } else if (scheme == PIN_NUM_SCHEME_GPIO) {
        pin_nums->gpio = pin;
        if (pin < 2) {
            pin_nums->board = pin + 1;
        } else if (pin < 6) {
            pin_nums->board = pin + 2;
        } else if (pin < 10) {
            pin_nums->board = pin + 3;
        } else if (pin < 14) {
            pin_nums->board = pin + 4;
        } else if (pin < 18) {
            pin_nums->board = pin + 5;
        } else if (pin < 22) {
            pin_nums->board = pin + 6;
        } else if (pin < 26) {
            pin_nums->board = pin + 7;
        } else if (pin < 28) {
            pin_nums->board = pin + 5;
        } else if (pin == 28) {
            pin_nums->board = pin + 6;
        } else {
            pin_nums->board = INST_NUM_INVALID;
            return error(CODE_INVALID_PARAM, "GPIO_PIN %i not supported on RP2040", pin);
        }
    } else {
        pin_nums->board = INST_NUM_INVALID;
        pin_nums->gpio = INST_NUM_INVALID;
        pin_nums->chip = INST_NUM_INVALID;
        return error(CODE_INVALID_PARAM, "pin_num_scheme %i not supported on RP2040", scheme);
    }
    pin_nums->chip = INST_NUM_INVALID;
    return CODE_SUCCESS;
}

bool hal_io_pin_reserved(pin_nums_t *pins) {
    if (pins->gpio >= 23 && pins->gpio < 26) {
        // these pins are reserved for internal board functions
        return true;
    }

    // TODO: modules need to be able to reserve pins for their own use via config?
    // if (pin_num == 12 || pin_num == 13) {
    //     // these pins are reserved for UART
    //     return true;
    // }

#if !CFG(IO_INIT_UART_PINS)
    // don't init 0/1 as they are used for UART debugging
    if (pins->gpio < 2) {
        return true;
    }
#endif

#if RP2PICO

#endif

#if RP2PICOW

#endif
    
    return false;
}

void hal_io_pin_init(io_pin_t *pin) {
    if (!hal_io_pin_reserved(&pin->pin_nums)) {
        gpio_init(pin->pin_num);
    }
}

void hal_io_pin_write(pin_number_t pin_num, bool value) {
    if (!__dir_matches(gpio_get_dir(pin_num), IO_DIR_OUT)) {
        // TODO: make this optional? adds overhead and can be the users responsibility
        gpio_set_dir(pin_num, true);
    }
    gpio_put(pin_num, value);
}

bool hal_io_pin_read(pin_number_t pin_num) {
    if (!__dir_matches(gpio_get_dir(pin_num), IO_DIR_IN)) {
        // TODO: make this optional? adds overhead and can be the users responsibility
        gpio_set_dir(pin_num, false);
    }
    return gpio_get(pin_num);
}

io_dir_t hal_io_pin_get_dir(io_pin_t *pin) {
    return __gpio_dir_convert(gpio_get_dir(pin->pin_num));
}

void hal_io_pin_set_dir(io_pin_t *pin, io_dir_t dir) {
    bool pico_dir = __io_dir_convert(dir);
    gpio_set_dir(pin->pin_num, pico_dir);

    // if (!gpio_get_dir(pin->pin_num) != pico_dir) {
    //     // TODO: make this optional? adds overhead and can be the users responsibility
    // }
}

io_pull_t hal_io_pin_get_pull(io_pin_t *pin) {
    if (gpio_is_pulled_up(pin->pin_num) && gpio_is_pulled_down(pin->pin_num)) {
        return IO_PULL_FLOAT;
    } else if (gpio_is_pulled_up(pin->pin_num)) {
        return IO_PULL_UP;
    } else if (gpio_is_pulled_down(pin->pin_num)) {
        return IO_PULL_DOWN;
    } else {
        return IO_PULL_NONE;
    }
}

void hal_io_pin_set_pull(io_pin_t *pin, io_pull_t pull) {
    if (pull == IO_PULL_UP) { // && !gpio_is_pulled_up(pin_num)) {
        gpio_pull_up(pin->pin_num);
    } else if (pull == IO_PULL_DOWN) { // && !gpio_is_pulled_down(pin_num)) {
        gpio_pull_down(pin->pin_num);
    } else if (pull == IO_PULL_FLOAT) {
        gpio_set_pulls(pin->pin_num, true, true);
    } else if (pull == IO_PULL_NONE) {
        gpio_disable_pulls(pin->pin_num);
    } else {
        error(CODE_UNIMPLEMENTED, "pull %i not supported on RP2040", pull);
    }
}

void hal_io_pin_set_drive(io_pin_t *pin, io_drive_t drive) {
    gpio_set_drive_strength(pin->pin_num, __convert_io_drive(drive));
}

io_drive_t hal_io_get_def_drive() {
    return IO_DRIVE_MEDIUM;
}

io_drive_t hal_io_pin_get_drive(io_pin_t *pin) {
    return __convert_gpio_drive_strength(gpio_get_drive_strength(pin->pin_num));
}

extern io_pin_function_t hal_io_pin_get_func(io_pin_t *pin) {
    gpio_function_t gpio_fx = gpio_get_function(pin->pin_num);
    return __convert_gpio_function(gpio_fx);
}

void hal_io_pin_set_func(io_pin_t *pin, io_pin_function_t new_func) {
    gpio_function_t gpio_fx = __convert_io_pin_function(new_func);

    if (gpio_fx == GPIO_FUNC_NULL) {
        hal_io_pin_deinit(pin);
    } else {
        gpio_set_function(pin->pin_num, gpio_fx);
    }
}

void hal_io_pin_deinit(io_pin_t *pin) {
    gpio_deinit(pin->pin_num);
}


#if OS_CAPS(IO_IRQ)

// static uint32_t __translate_irq_flags(irq_flags_tr irq_flags) {
//     uint32_t flags = 0;

//     if (irq_flags & IRQ_FLAG_EDGE_RISE) {
//         flags |= GPIO_IRQ_EDGE_RISE;
//     }
//     if (irq_flags & IRQ_FLAG_EDGE_FALL) {
//         flags |= GPIO_IRQ_EDGE_FALL;
//     }
//     if (irq_flags & IRQ_FLAG_HIGH) {
//         flags |= GPIO_IRQ_LEVEL_HIGH;
//     }
//     if (irq_flags & IRQ_FLAG_LOW) {
//         flags |= GPIO_IRQ_LEVEL_LOW;
//     }

//     return flags;
// }

static uint32_t __translate_irq_event_types(irq_event_type_t event_types) {
    uint32_t flags = 0;

    if (has_flags(event_types, IRQ_EVENT_TYPE_EDGE_RISE)) {
        flags |= GPIO_IRQ_EDGE_RISE;
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_EDGE_FALL)) {
        flags |= GPIO_IRQ_EDGE_FALL;
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_HIGH)) {
        flags |= GPIO_IRQ_LEVEL_HIGH;
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_LOW)) {
        flags |= GPIO_IRQ_LEVEL_LOW;
    }

    return flags;
}

// static irq_flags_t __translate_event_mask(uint32_t event_mask) {
//     irq_flags_t flags = 0;

//     if (has_flags(event_mask, GPIO_IRQ_EDGE_RISE)) {
//         set_flags(flags, IRQ_FLAG_EDGE_RISE, true);
//     }
//     if (has_flags(event_mask, GPIO_IRQ_EDGE_FALL)) {
//         set_flags(flags, IRQ_FLAG_EDGE_FALL, true);
//     }
//     if (has_flags(event_mask, GPIO_IRQ_LEVEL_HIGH)) {
//         set_flags(flags, IRQ_FLAG_HIGH, true);
//     }
//     if (has_flags(event_mask, GPIO_IRQ_LEVEL_LOW)) {
//         set_flags(flags, IRQ_FLAG_LOW, true);
//     }
//     return flags;
// }

static irq_event_type_t __translate_event_mask(uint32_t event_mask) {
    irq_event_type_t events = IRQ_EVENT_TYPE_NONE;

    if (has_flags(event_mask, GPIO_IRQ_EDGE_RISE)) {
        set_flags(events, IRQ_EVENT_TYPE_EDGE_RISE, true);
    }
    if (has_flags(event_mask, GPIO_IRQ_EDGE_FALL)) {
        set_flags(events, IRQ_EVENT_TYPE_EDGE_FALL, true);
    }
    if (has_flags(event_mask, GPIO_IRQ_LEVEL_HIGH)) {
        set_flags(events, IRQ_EVENT_TYPE_HIGH, true);
    }
    if (has_flags(event_mask, GPIO_IRQ_LEVEL_LOW)) {
        set_flags(events, IRQ_EVENT_TYPE_LOW, true);
    }
    return events;
}

static void __dispose_irq_args(event_args_t *eargs) {
    if (eargs != NULL && eargs->args != NULL) {
        FREE(eargs->args);
    }
}

static void __gpio_irq_handler(uint gpio, uint32_t event_mask) {
    // acknowledgement happens automatically in the pico SDK for GPIO IRQ's
    // gpio_acknowledge_irq(gpio, event_mask);

    irq_t *irq = board_get_irq_type(sys.board, IRQ_TYPE_GPIO, gpio);
    if (irq == NULL) {
        error(CODE_NULL_REF, "no IRQ registered for GPIO %i", gpio);
        return;
    }
    irq_begin_active(irq);
    io_pin_t *pin = board_get_pin(sys.board, gpio, PIN_NUM_SCHEME_GPIO);
    irq_event_type_t irq_events = __translate_event_mask(event_mask);
    gpio_irq_event_args_t *args = MALLOC(sizeof(gpio_irq_event_args_t));
    if (args == NULL) {
        error(CODE_ALLOC_FAIL, "failed to allocate gpio_irq_event_args_t");
        return;
    }
    args->pin = pin;
    args->event_mask = irq_events;

    // TODO: need a way to stop cascading event like this? or just let them all run
    // and the user needs to be aware and account for it
    if (irq->handler != NULL) {
        // call any explicitly set handler first
        irq->handler();
    }

    irq_try_raise_event(irq, &IRQ_EVENT_TRIGGERED, args, __dispose_irq_args);
    irq_try_raise_event(irq, &IRQ_EVENT_GPIO, args, __dispose_irq_args);

    if (has_flags(event_mask, GPIO_IRQ_EDGE_RISE)) {
        irq_try_raise_event(irq, &IRQ_EVENT_EDGE_RISE, args, __dispose_irq_args);
        irq_try_raise_event(irq, &IRQ_EVENT_EDGE_CHANGE, args, __dispose_irq_args);
    } else if (has_flags(event_mask, GPIO_IRQ_EDGE_FALL)) {
        irq_try_raise_event(irq, &IRQ_EVENT_EDGE_FALL, args, __dispose_irq_args);
        irq_try_raise_event(irq, &IRQ_EVENT_EDGE_CHANGE, args, __dispose_irq_args);
    }

    if (has_flags(event_mask, GPIO_IRQ_LEVEL_HIGH)) {
        irq_try_raise_event(irq, &IRQ_EVENT_HIGH, args, __dispose_irq_args);
    } else if (has_flags(event_mask, GPIO_IRQ_LEVEL_LOW)) {
        irq_try_raise_event(irq, &IRQ_EVENT_LOW, args, __dispose_irq_args);
    }
    irq_end_active(irq);
}

code_t rp2_gpio_irq_enable(pin_number_t pin_num, irq_event_type_t event_types, bool enabled) {
    gpio_set_irq_enabled_with_callback(pin_num, 
        __translate_irq_event_types(event_types), 
        enabled, 
        enabled ? __gpio_irq_handler : NULL);
    return CODE_HANDLED;
}


code_t hal_io_init() {
    code_t result = CODE_SUCCESS;

    if (!stdio_init_all()) {
        result = CODE_UNINITIALIZED;
    }

    return result;
}

#endif

#endif
