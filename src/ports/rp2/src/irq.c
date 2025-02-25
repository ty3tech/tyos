#include "t3_common.h"
#include "t3/rp2/irq.h"
#include "t3/rp2/io.h"
#include "t3/rp2/dma.h"


#if OS_CAPS(IO_IRQ)

#include "hardware/structs/nvic.h"
#include "hardware/regs/m0plus.h"

 /* 
 * Interrupts are numbered as follows, a set of defines is available (intctrl.h) with these names to avoid using the numbers directly.
 *
 * IRQ | Interrupt Source
 * ----|-----------------
 *  0 | TIMER_IRQ_0
 *  1 | TIMER_IRQ_1
 *  2 | TIMER_IRQ_2
 *  3 | TIMER_IRQ_3
 *  4 | PWM_IRQ_WRAP
 *  5 | USBCTRL_IRQ
 *  6 | XIP_IRQ
 *  7 | PIO0_IRQ_0
 *  8 | PIO0_IRQ_1
 *  9 | PIO1_IRQ_0
 * 10 | PIO1_IRQ_1
 * 11 | DMA_IRQ_0
 * 12 | DMA_IRQ_1
 * 13 | IO_IRQ_BANK0
 * 14 | IO_IRQ_QSPI
 * 15 | SIO_IRQ_PROC0
 * 16 | SIO_IRQ_PROC1
 * 17 | CLOCKS_IRQ
 * 18 | SPI0_IRQ
 * 19 | SPI1_IRQ
 * 20 | UART0_IRQ
 * 21 | UART1_IRQ
 * 22 | ADC0_IRQ_FIFO
 * 23 | I2C0_IRQ
 * 24 | I2C1_IRQ
 * 25 | RTC_IRQ
 *
 */


#define RP2_IRQ_MAX 31
#define RP2_USER_IRQ_MIN 26
#define RP2_USER_IRQ_MAX RP2_IRQ_MAX

static priority_t __translate_priority(priority_t priority) {
    // NVIC priority is 0x00=max, 0xff=min, 0x80=default
    // OS priority is 0xff=max, 0x00=min, 0x80=default

    // reverse priority range
    return PICO_LOWEST_IRQ_PRIORITY - priority;
}

irq_type_t rp2_irq_num_to_type(inst_num_t inst_num) {
    if (inst_num <= TIMER_IRQ_3) {
        return IRQ_TYPE_TIMER;
    } else if (inst_num == PWM_IRQ_WRAP) {
        return IRQ_TYPE_PWM;
    } else if (inst_num == USBCTRL_IRQ) {
        return IRQ_TYPE_USB;
    } else if (inst_num == XIP_IRQ) {
        return IRQ_TYPE_XIP;
    } else if (inst_num <= PIO1_IRQ_1) {
        return IRQ_TYPE_PIO;
    } else if (inst_num <= DMA_IRQ_1) {
        return IRQ_TYPE_DMA;
    } else if (inst_num == IO_IRQ_BANK0) {
        return IRQ_TYPE_GPIO; // TODO: ??
    } else if (inst_num == IO_IRQ_QSPI) {
        return IRQ_TYPE_QSPI; // TODO: how to handle r/w hardware
    } else if (inst_num <= SIO_IRQ_PROC1) {
        return IRQ_TYPE_GPIO; // TODO: ??
    } else if (inst_num == CLOCKS_IRQ) {
        return IRQ_TYPE_CLOCK;
    } else if (inst_num <= SPI1_IRQ) {
        return IRQ_TYPE_SPI;
    } else if (inst_num <= UART1_IRQ) {
        return IRQ_TYPE_UART;
    } else if (inst_num == ADC_IRQ_FIFO) {
        return IRQ_TYPE_ADC;
    } else if (inst_num <= I2C1_IRQ) {
        return IRQ_TYPE_I2C;
    } else if (inst_num == RTC_IRQ) {
        return IRQ_TYPE_RTC;
    } else if (inst_num >= RP2_USER_IRQ_MIN && inst_num <= RP2_USER_IRQ_MAX) {
        return IRQ_TYPE_USER;
    } else {
        return IRQ_TYPE_UNKNOWN;
    }
}

inst_num_t rp2_irq_type_to_num(irq_type_t irq_type, inst_num_t sub_inst_num) {
    if (irq_type == IRQ_TYPE_ADC) {
        return (inst_num_t)ADC_IRQ_FIFO;
    } else if (irq_type == IRQ_TYPE_CLOCK) {
        return (inst_num_t)CLOCKS_IRQ;
    } else if (irq_type == IRQ_TYPE_DMA) {
        return (inst_num_t)clampu32(DMA_IRQ_0 + sub_inst_num, DMA_IRQ_0, DMA_IRQ_1);
    } else if (irq_type == IRQ_TYPE_GPIO) {
        return (inst_num_t)clampu32(SIO_IRQ_PROC0 + get_core_num(), SIO_IRQ_PROC0, SIO_IRQ_PROC1);
        // return (inst_num_t)IO_IRQ_BANK0;
    } else if (irq_type == IRQ_TYPE_I2C) {
        return (inst_num_t)clampu32(I2C0_IRQ + sub_inst_num, I2C0_IRQ, I2C1_IRQ);
    } else if (irq_type == IRQ_TYPE_PIO) {
        return (inst_num_t)clampu32(PIO0_IRQ_0 + sub_inst_num, PIO0_IRQ_0, PIO1_IRQ_1);
    } else if (irq_type == IRQ_TYPE_PWM) {
        return (inst_num_t)PWM_IRQ_WRAP;
    } else if (irq_type == IRQ_TYPE_QSPI) {
        return (inst_num_t)IO_IRQ_QSPI;
    } else if (irq_type == IRQ_TYPE_RTC) {
        return (inst_num_t)RTC_IRQ;
    } else if (irq_type == IRQ_TYPE_SPI) {
        return (inst_num_t)clampu32(SPI0_IRQ + sub_inst_num, SPI0_IRQ, SPI1_IRQ);
    } else if (irq_type == IRQ_TYPE_TIMER) {
        return (inst_num_t)clampu32(TIMER_IRQ_0 + sub_inst_num, TIMER_IRQ_3, DMA_IRQ_1);
    } else if (irq_type == IRQ_TYPE_UART) {
        return (inst_num_t)clampu32(UART0_IRQ + sub_inst_num, UART0_IRQ, UART1_IRQ);
    } else if (irq_type == IRQ_TYPE_USB) {
        return (inst_num_t)USBCTRL_IRQ;
    } else if (irq_type == IRQ_TYPE_XIP) {
        return (inst_num_t)XIP_IRQ;
    } else {
        return (inst_num_t)INST_NUM_INVALID;
    }
}

inst_num_t hal_irq_get_type_inst(irq_type_t irq_type, inst_num_t sub_inst_num) {
    return rp2_irq_type_to_num(irq_type, sub_inst_num);
}

static void __gpio_irq_handler(uint gpio, uint32_t events) {
}


void hal_irq_disable_all() {
    irq_set_mask_enabled(BOARD_IRQ_COUNT, false);
}

static code_t __validate_irq(irq_t *irq) {
    if (irq->inst_num > RP2_IRQ_MAX) {
        return error(CODE_INVALID_PARAM, "irq number %i is out of range", irq->inst_num);
    } else if (irq->type == IRQ_TYPE_USER && irq->inst_num < RP2_USER_IRQ_MIN) {
        return error(CODE_INVALID_PARAM, "user irq number %i is out of range", irq->inst_num);
    }

    int priority = __translate_priority(irq->priority);
    if (priority > PICO_LOWEST_IRQ_PRIORITY || priority < PICO_HIGHEST_IRQ_PRIORITY) {
        return error(CODE_INVALID_PARAM, "priority %i is out of range", priority);
    }

    return CODE_UNHANDLED; // it's what the outer scope expects
}

code_t hal_irq_init(irq_t *self) {
    code_t result = __validate_irq(self);
    if (result != CODE_UNHANDLED) {
        return result;
    }

    // TODO: set irq's to user mode until they are claimed for hardware use?
    self->type = rp2_irq_num_to_type(self->inst_num);
    set_flags(self->flags, IRQ_FLAG_HARDWARE, self->inst_num < RP2_USER_IRQ_MIN);
    set_flags(self->flags, IRQ_FLAG_USER, self->inst_num >= RP2_USER_IRQ_MIN);
    self->priority = __translate_priority(has_flags(self->flags, IRQ_FLAG_HARDWARE) ? IRQ_PRIORITY_HW_DEF : IRQ_PRIORITY_USER_DEF);

    
    if (self->type == IRQ_TYPE_UART) {
        // UART IRQ initialization
    } else if (self->type == IRQ_TYPE_GPIO) {
        // GPIO IRQ initialization
    } else if (self->type == IRQ_TYPE_DMA) {
        // DMA IRQ initialization
    }

    

    // if (result == CODE_UNHANDLED) {
    //     irq_set_enabled(self->inst_num, false);
    // }

    return CODE_SUCCESS;
}

#define RP2_IRQ_FLAGS_HANDLER_SET IRQ_FLAG_PORT << 0
// #define __RP2_NEXT_FLAGS1 IRQ_FLAGS_PORT << 1
// #define __RP2_NEXT_FLAGS2 IRQ_FLAGS_PORT << 2 // etc..


__attribute__((weak)) code_t rp2_uart_irq_enable(irq_t *irq, bool enable) {
    return CODE_UNHANDLED;
}

__attribute__((weak)) code_t rp2_spi_irq_enable(irq_t *irq, bool enable) {
    return CODE_UNHANDLED;
}

code_t hal_irq_enable(irq_t *self) {
    code_t result = __validate_irq(self);
    if (result != CODE_UNHANDLED) {
        return result;
    }

    if (self->inst_num > RP2_IRQ_MAX) {
        return error(CODE_INVALID_PARAM, "IRQ number %i is out of range", self->inst_num);
    }
    
    if (self->type == IRQ_TYPE_UART) {
        result = rp2_uart_irq_enable(self, true);
    } else if (self->type == IRQ_TYPE_SPI) {
        result = rp2_spi_irq_enable(self, true);
    } else if (self->type == IRQ_TYPE_I2C) {
    } else if (self->type == IRQ_TYPE_GPIO) {
        result = rp2_gpio_irq_enable(self->sub_inst_num, self->flags, true);
    } else if (self->type == IRQ_TYPE_DMA) {
        result = rp2_dma_ch_irq_set_enabled(self, true);
    } else if (self->type == IRQ_TYPE_USER) {
        if (self->inst_num < RP2_USER_IRQ_MIN) {
            return error(CODE_INVALID_PARAM, "User IRQ number %i is out of range", self->inst_num);
        }
    } else {
        return error(CODE_UNIMPLEMENTED, "unimplemented irq: inst=%i, type=%i", self->inst_num, self->type);
    }

    if (result != CODE_HANDLED) {
        if (self->handler != NULL) {

        } else if (self->handler != NULL) {
            irq_set_exclusive_handler(self->inst_num, self->handler);
            set_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET, true); 
        } else if (has_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET)) {
            // TODO: should we assume we're clearing here? or should we just leave whatever is set alone?
            irq_handler_t handler = irq_get_exclusive_handler(self->inst_num);
            irq_remove_handler(self->inst_num, handler);
            set_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET, false); 
        } else {
            // no handler specified by port or user... generic unhandled_irq event?
        }
        set_flags(self->flags, IRQ_FLAG_ENABLED, true);
        irq_set_enabled(self->inst_num, true);
        result = CODE_SUCCESS;
    }

    return result;
}

code_t hal_irq_disable(irq_t *self) {
    code_t result = __validate_irq(self);
    if (result != CODE_UNHANDLED) {
        return result;
    }

    if (self->type == IRQ_TYPE_UART) {
        result = rp2_uart_irq_enable(self, false);
    } else if (self->type == IRQ_TYPE_SPI) {
    } else if (self->type == IRQ_TYPE_I2C) {
    } else if (self->type == IRQ_TYPE_GPIO) {
        result = rp2_gpio_irq_enable(self->sub_inst_num, self->flags, false);
    } else if (self->type == IRQ_TYPE_DMA) {
    } else {
        return error(CODE_UNIMPLEMENTED, "unimplemented irq: inst=%i, type=%i", self->inst_num, self->type);
    }

    if (result != CODE_HANDLED) {
        if (self->handler != NULL) {
            irq_remove_handler(self->inst_num, self->handler);
        } else if (has_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET)) {
            // TODO: should we assume we're clearing here? or should we just leave whatever is set alone?
            irq_handler_t handler = irq_get_exclusive_handler(self->inst_num);
            irq_remove_handler(self->inst_num, handler);
        }
        set_flags(self->flags, IRQ_FLAG_ENABLED | RP2_IRQ_FLAGS_HANDLER_SET, false); 
        irq_set_enabled(self->inst_num, false);
        result = CODE_SUCCESS;
    }

    return result;
}

code_t hal_irq_set_priority(irq_t *irq, priority_t new_priority) {
    irq->priority = new_priority;
    code_t result = __validate_irq(irq);
    if (result != CODE_UNHANDLED) {
        return result;
    }

    irq_set_priority(irq->inst_num, __translate_priority(irq->priority));

    return CODE_SUCCESS;
}

//**** IRQ EVENTS ****//
void hal_io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler) {
    gpio_set_irq_enabled_with_callback(pin_num, event_mask, enabled, (gpio_irq_callback_t)handler);
}

void hal_io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled) {
    gpio_set_irq_enabled(pin_num, event_mask, enabled);
}

#endif