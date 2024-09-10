#include "t3/rp2/io.h"
#include "t3/io/irq.h"
#include "t3/sys/os.h"
#include "t3/log.h"

bool __io_dir_convert(io_dir_t io_dir) {
    return io_dir == IO_DIR_OUT;
}

io_dir_t __pico_dir_convert(bool pico_dir) {
    return pico_dir ? IO_DIR_OUT : IO_DIR_IN;
}

bool __dir_matches(int8_t pico_dir, io_dir_t io_dir) {
    if (pico_dir == GPIO_OUT) {
        return io_dir == IO_DIR_OUT;
    } else if (pico_dir == GPIO_IN) {
        return io_dir == IO_DIR_IN;
    } else {
        // unknown state, raise here?
        return false;
    }
}

gpio_function_t __convert_io_pin_function(io_pin_function_t pin_fx) {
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
        default:
            error(CODE_INVALID_PARAM, "io_pin_function %i not supported on RP2040", pin_fx);
            return GPIO_FUNC_NULL;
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



bool hal_io_pin_reserved(pin_number_t pin_num) {
    if (pin_num >= 23 && pin_num < 26) {
        // these pins are reserved for internal board functions
        return true;
    }

    if (pin_num == 12 || pin_num == 13) {
        // these pins are reserved for UART
        return true;
    }

#ifndef INIT_UART
    // don't init 0/1 as they are used for UART debugging
    if (pin_num < 2) {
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
    if (!hal_io_pin_reserved(pin->pin_num)) {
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


void hal_io_pin_set_dir(pin_number_t pin_num, io_dir_t dir) {
    bool pico_dir = __io_dir_convert(dir);

    if (!gpio_get_dir(pin_num) != pico_dir) {
        // TODO: make this optional? adds overhead and can be the users responsibility
        gpio_set_dir(pin_num, pico_dir);
    }
}

code_t hal_io_pin_set_pull(pin_number_t pin_num, io_pull_t pull) {
    if (pull == IO_PULL_UP) { // && !gpio_is_pulled_up(pin_num)) {
        gpio_pull_up(pin_num);
    } else if (pull == IO_PULL_DOWN) { // && !gpio_is_pulled_down(pin_num)) {
        gpio_pull_down(pin_num);
    } else if (pull == IO_PULL_FLOAT) {
        gpio_set_pulls(pin_num, true, true);
    } else if (pull == IO_PULL_NONE) {
        gpio_disable_pulls(pin_num);
    } else {
        return error(CODE_UNIMPLEMENTED, "pull %i not supported on RP2040", pull);
    }

    return CODE_SUCCESS;
}

extern io_pin_function_t hal_io_pin_get_function(pin_number_t pin_num) {
    gpio_function_t gpio_fx = gpio_get_function(pin_num);
    return __convert_gpio_function(gpio_fx);
}

code_t hal_io_pin_set_function(io_pin_t *self, io_pin_function_t current_fx, io_pin_function_t new_fx) {
    gpio_function_t gpio_fx = __convert_io_pin_function(new_fx);

    if (gpio_fx == GPIO_FUNC_NULL) {
        return CODE_INVALID_PARAM;
    } else {
        if (current_fx != IO_PIN_FUNC_DEFAULT) {
            hal_io_pin_deinit(self->pin_num);
        }
        gpio_set_function(self->pin_num, gpio_fx);

        return CODE_SUCCESS;
    }
}

void hal_io_pin_deinit(pin_number_t pin_num) {
    gpio_deinit(pin_num);
}

static uint32_t __translate_irq_flags(irq_flags_tr irq_flags) {
    uint32_t flags = 0;

    if (irq_flags & IRQ_FLAG_EDGE_RISE) {
        flags |= GPIO_IRQ_EDGE_RISE;
    }
    if (irq_flags & IRQ_FLAG_EDGE_FALL) {
        flags |= GPIO_IRQ_EDGE_FALL;
    }
    if (irq_flags & IRQ_FLAG_HIGH) {
        flags |= GPIO_IRQ_LEVEL_HIGH;
    }
    if (irq_flags & IRQ_FLAG_LOW) {
        flags |= GPIO_IRQ_LEVEL_LOW;
    }

    return flags;
}

static void __gpio_irq_handler(uint gpio, uint32_t event_mask) {
    gpio_acknowledge_irq(gpio, event_mask);

    irq_t *irq = board_get_irq_type(sys.board, IRQ_TYPE_GPIO, gpio);
    io_pin_t *pin = board_get_pin(sys.board, gpio);

    if (has_flags(event_mask, GPIO_IRQ_EDGE_RISE)) {
        event_manager_emit(&irq->events, &IRQ_EVENT_EDGE_RISE, irq, pin);
        event_manager_emit(&irq->events, &IRQ_EVENT_EDGE_CHANGE, irq, pin);
    } else if (has_flags(event_mask, IRQ_FLAG_EDGE_FALL)) {
        event_manager_emit(&irq->events, &IRQ_EVENT_EDGE_FALL, irq, pin);
        event_manager_emit(&irq->events, &IRQ_EVENT_EDGE_CHANGE, irq, pin);
    }

    if (has_flags(event_mask, GPIO_IRQ_LEVEL_HIGH)) {
        event_manager_emit(&irq->events, &IRQ_EVENT_HIGH, irq, pin);
    } else if (has_flags(event_mask, GPIO_IRQ_LEVEL_LOW)) {
        event_manager_emit(&irq->events, &IRQ_EVENT_LOW, irq, pin);
    }
}

code_t rp2_gpio_irq_enable(pin_number_t pin_num, irq_flags_tr irq_flags, bool enabled) {
    gpio_set_irq_enabled_with_callback(pin_num, __translate_irq_flags(irq_flags), enabled, enabled ? __gpio_irq_handler : NULL);
    return CODE_HANDLED;
}