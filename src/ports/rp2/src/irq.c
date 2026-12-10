#include "t3_common.h"
#include "t3/rp2/core.h"
#include "t3/rp2/irq.h"
#include "t3/rp2/io.h"
#include "t3/rp2/dma.h"


#if OS_CAPS(IO_IRQ)

#include "hardware/structs/nvic.h"
#include "hardware/regs/intctrl.h"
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
// typedef enum irq_num_rp2350 {
//     TIMER0_IRQ_0 = 0, ///< Select TIMER0's IRQ 0 output
//     TIMER0_IRQ_1 = 1, ///< Select TIMER0's IRQ 1 output
//     TIMER0_IRQ_2 = 2, ///< Select TIMER0's IRQ 2 output
//     TIMER0_IRQ_3 = 3, ///< Select TIMER0's IRQ 3 output
//     TIMER1_IRQ_0 = 4, ///< Select TIMER1's IRQ 0 output
//     TIMER1_IRQ_1 = 5, ///< Select TIMER1's IRQ 1 output
//     TIMER1_IRQ_2 = 6, ///< Select TIMER1's IRQ 2 output
//     TIMER1_IRQ_3 = 7, ///< Select TIMER1's IRQ 3 output
//     PWM_IRQ_WRAP_0 = 8, ///< Select PWM's IRQ_WRAP 0 output
//     PWM_IRQ_WRAP_1 = 9, ///< Select PWM's IRQ_WRAP 1 output
//     DMA_IRQ_0 = 10, ///< Select DMA's IRQ 0 output
//     DMA_IRQ_1 = 11, ///< Select DMA's IRQ 1 output
//     DMA_IRQ_2 = 12, ///< Select DMA's IRQ 2 output
//     DMA_IRQ_3 = 13, ///< Select DMA's IRQ 3 output
//     USBCTRL_IRQ = 14, ///< Select USBCTRL's IRQ output
//     PIO0_IRQ_0 = 15, ///< Select PIO0's IRQ 0 output
//     PIO0_IRQ_1 = 16, ///< Select PIO0's IRQ 1 output
//     PIO1_IRQ_0 = 17, ///< Select PIO1's IRQ 0 output
//     PIO1_IRQ_1 = 18, ///< Select PIO1's IRQ 1 output
//     PIO2_IRQ_0 = 19, ///< Select PIO2's IRQ 0 output
//     PIO2_IRQ_1 = 20, ///< Select PIO2's IRQ 1 output
//     IO_IRQ_BANK0 = 21, ///< Select IO_BANK0's IRQ output
//     IO_IRQ_BANK0_NS = 22, ///< Select IO_BANK0_NS's IRQ output
//     IO_IRQ_QSPI = 23, ///< Select IO_QSPI's IRQ output
//     IO_IRQ_QSPI_NS = 24, ///< Select IO_QSPI_NS's IRQ output
//     SIO_IRQ_FIFO = 25, ///< Select SIO's IRQ_FIFO output
//     SIO_IRQ_BELL = 26, ///< Select SIO's IRQ_BELL output
//     SIO_IRQ_FIFO_NS = 27, ///< Select SIO_NS's IRQ_FIFO output
//     SIO_IRQ_BELL_NS = 28, ///< Select SIO_NS's IRQ_BELL output
//     SIO_IRQ_MTIMECMP = 29, ///< Select SIO_IRQ_MTIMECMP's IRQ output
//     CLOCKS_IRQ = 30, ///< Select CLOCKS's IRQ output
//     SPI0_IRQ = 31, ///< Select SPI0's IRQ output
//     SPI1_IRQ = 32, ///< Select SPI1's IRQ output
//     UART0_IRQ = 33, ///< Select UART0's IRQ output
//     UART1_IRQ = 34, ///< Select UART1's IRQ output
//     ADC_IRQ_FIFO = 35, ///< Select ADC's IRQ_FIFO output
//     I2C0_IRQ = 36, ///< Select I2C0's IRQ output
//     I2C1_IRQ = 37, ///< Select I2C1's IRQ output
//     OTP_IRQ = 38, ///< Select OTP's IRQ output
//     TRNG_IRQ = 39, ///< Select TRNG's IRQ output
//     PROC0_IRQ_CTI = 40, ///< Select PROC0's IRQ_CTI output
//     PROC1_IRQ_CTI = 41, ///< Select PROC1's IRQ_CTI output
//     PLL_SYS_IRQ = 42, ///< Select PLL_SYS's IRQ output
//     PLL_USB_IRQ = 43, ///< Select PLL_USB's IRQ output
//     POWMAN_IRQ_POW = 44, ///< Select POWMAN's IRQ_POW output
//     POWMAN_IRQ_TIMER = 45, ///< Select POWMAN's IRQ_TIMER output
//     SPARE_IRQ_0 = 46, ///< Select SPARE IRQ 0
//     SPARE_IRQ_1 = 47, ///< Select SPARE IRQ 1
//     SPARE_IRQ_2 = 48, ///< Select SPARE IRQ 2
//     SPARE_IRQ_3 = 49, ///< Select SPARE IRQ 3
//     SPARE_IRQ_4 = 50, ///< Select SPARE IRQ 4
//     SPARE_IRQ_5 = 51, ///< Select SPARE IRQ 5
//     IRQ_COUNT
// } irq_num_t;
// #endif
 

typedef struct {
    irq_type_t irq_type;
    irq_enable_cb pre_cb;
    irq_enable_cb post_cb;
} irq_init_cb_entry_t;

static irq_init_cb_entry_t __irq_init_cb_table[IRQ_TYPE_COUNT] = {0};


// #define RP2_IRQ_MAX 31
// #define RP2_USER_IRQ_MIN 26
// #define RP2_USER_IRQ_MAX RP2_IRQ_MAX

static priority_t __translate_priority(priority_t priority) {
    // NVIC priority is 0x00=max, 0xff=min, 0x80=default
    // OS priority is 0xff=max, 0x00=min, 0x80=default

    // reverse priority range
    return PICO_LOWEST_IRQ_PRIORITY - priority;
}


inst_num_t hal_irq_get_type_inst(irq_type_t irq_type, inst_num_t sub_inst_num) {
    return rp2_irq_type_to_num(irq_type, sub_inst_num);
}

static code_t __validate_irq_inst_num(inst_num_t inst_num) {
    if (inst_num > RP2_IRQ_MAX) {
        return error(CODE_INVALID_PARAM, "irq number %i is out of range", inst_num);
    }
    return CODE_SUCCESS;
}
    
static code_t __validate_irq(irq_t *irq) {
    try_fail(__validate_irq_inst_num(irq->inst_num));
    
    if (irq->type == IRQ_TYPE_USER && irq->inst_num < RP2_USER_IRQ_MIN) {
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

    irq_enable_cb pre_cb = __irq_init_cb_table[self->type].pre_cb;
    irq_enable_cb post_cb = __irq_init_cb_table[self->type].post_cb;

    if (pre_cb != NULL) {
        result = pre_cb(self, true);
    } else {
        if (self->type == IRQ_TYPE_UART) {
    #if OS_CAPS(IO_UART)
            result = rp2_uart_irq_enable(self, true);
    #endif
        } else if (self->type == IRQ_TYPE_SPI) {
    #if OS_CAPS(IO_SPI)
            result = rp2_spi_irq_enable(self, true);
    #endif
        } else if (self->type == IRQ_TYPE_I2C) {
    #if OS_CAPS(IO_SPI)
            // TODO: implement?
    #endif
        } else if (self->type == IRQ_TYPE_GPIO) {
    #if OS_CAPS(IO_GPIO)
            result = rp2_gpio_irq_enable(self->sub_inst_num, self->event_types, true);
    #endif
        } else if (self->type == IRQ_TYPE_DMA) {
    #if OS_CAPS(IO_DMA)
            // inst_num_t dma_inst = DMA_IRQ_INST_TO_DMA_CH(self->inst_num);
            // dma_channel_t *dma = board_get_dma_ch(board_get_local(), dma_inst);

            // if (dma == NULL) {
            //     error(CODE_INVALID_INST, "hal_irq_enable: failed to get DMA channel for irq %i", self->inst_num);
            //     return CODE_UNHANDLED;
            // }

            // a DMA line is shared by several channels. only the line is set up here (its
            // handler; the NVIC enable follows below). each channel's own enable bit is
            // switched by the DMA layer through hal_dma_ch_irq_set_enabled.
            result = rp2_dma_irq_line_prepare(self);
    #endif
        } else if (self->type == IRQ_TYPE_USER) {
            if (self->inst_num < RP2_USER_IRQ_MIN) {
                return error(CODE_INVALID_PARAM, "User IRQ number %i is out of range", self->inst_num);
            }
        } else {
            return error(CODE_UNIMPLEMENTED, "unimplemented irq: inst=%i, type=%i", self->inst_num, self->type);
        }
    }

    if (FAILURE) {
        return error(result, "hal_irq_enable: failed to enable irq%i.%i", self->inst_num, self->sub_inst_num);
    } else if (result != CODE_HANDLED) {
        // if an implementation-specific handler returns CODE_HANDLED, it indicates that it took
        // care of the below functions on its own. otherwise, we need to hook up the generic
        // irq handler below
        if (self->handler != NULL) {
            irq_set_exclusive_handler(self->inst_num, self->handler);
            set_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET, true); 
        } else if (has_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET)) {
            // TODO: should we assume we're clearing here? or should we just leave whatever is set alone?
            error(CODE_INVALID_STATE, "hal_irq_enable: irq%i.%i has RP2_IRQ_FLAGS_HANDLER_SET set but no handler specified, clearing handler", self->inst_num, self->sub_inst_num);
            irq_handler_t handler = irq_get_exclusive_handler(self->inst_num);
            if (handler != NULL) {
                irq_remove_handler(self->inst_num, handler);
            }
            set_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET, false);
        } else {
            // no handler specified by port or user... generic unhandled_irq event?
            warn("no handler specified for irq%i.%i", self->inst_num, self->sub_inst_num);
        }
        set_flags(self->flags, IRQ_FLAG_ENABLED, true);
        hal_irq_set_priority(self->inst_num, __translate_priority(self->priority));
        irq_set_enabled(self->inst_num, true);
        result = CODE_SUCCESS;
    }

    if (post_cb != NULL) {
        result = post_cb(self, true);
    }

    return result;
}

code_t hal_irq_disable(irq_t *self) {
    code_t result = __validate_irq(self);
    if (result != CODE_UNHANDLED) {
        return result;
    }

    irq_enable_cb pre_cb = __irq_init_cb_table[self->type].pre_cb;
    irq_enable_cb post_cb = __irq_init_cb_table[self->type].post_cb;

    if (pre_cb != NULL) {
        result = pre_cb(self, false);
    } else {
        if (self->type == IRQ_TYPE_UART) {
    #if OS_CAPS(IO_UART)
            result = rp2_uart_irq_enable(self, false);
    #endif
        } else if (self->type == IRQ_TYPE_SPI) {
        } else if (self->type == IRQ_TYPE_I2C) {
        } else if (self->type == IRQ_TYPE_GPIO) {
    #if OS_CAPS(IO_GPIO)
            result = rp2_gpio_irq_enable(self->sub_inst_num, self->event_types, false);
    #endif
        } else if (self->type == IRQ_TYPE_DMA) {
            // nothing channel-specific: the DMA layer has already switched off the last
            // channel on this line (hal_dma_ch_irq_set_enabled). the line goes off below.
        } else if (self->type == IRQ_TYPE_PIO) {
            
        } else {
            return error(CODE_UNIMPLEMENTED, "unimplemented irq: inst=%i, type=%i", self->inst_num, self->type);
        }
    }

    if (result != CODE_HANDLED) {
        if (self->handler != NULL) {
            irq_remove_handler(self->inst_num, self->handler);
        } else if (has_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET)) {
            // TODO: should we assume we're clearing here? or should we just leave whatever is set alone?
            irq_handler_t handler = irq_get_exclusive_handler(self->inst_num);

            if (handler != NULL) {
                irq_remove_handler(self->inst_num, handler);
            } else {
                warn("no exclusive handler set for irq%i", self->inst_num);
            }
        }
        set_flags(self->flags, IRQ_FLAG_ENABLED | RP2_IRQ_FLAGS_HANDLER_SET, false); 
        irq_set_enabled(self->inst_num, false);
        hal_irq_set_priority(self->inst_num, PICO_LOWEST_IRQ_PRIORITY);
        result = CODE_SUCCESS;
    }

    if (post_cb != NULL) {
        result = post_cb(self, false);
    }

    return result;
}

code_t hal_irq_set_priority(inst_num_t inst_num, priority_t new_priority) {
    code_t result = __validate_irq_inst_num(inst_num);
    if (result != CODE_UNHANDLED) {
        return result;
    }

    irq_set_priority(inst_num, __translate_priority(new_priority));

    return CODE_SUCCESS;
}

code_t rp2_irq_register_irq_init(irq_type_t irq_type, irq_enable_cb pre_cb, irq_enable_cb post_cb) {
    if (irq_type < 0 || irq_type >= IRQ_TYPE_COUNT) {
        return error(CODE_INVALID_ARGS, "invalid irq type");
    }
    if (__irq_init_cb_table[irq_type].irq_type != IRQ_TYPE_UNKNOWN) {
        warn("irq init callback already registered for irq type %i, overwriting", irq_type);
    }
    __irq_init_cb_table[irq_type].irq_type = irq_type;
    __irq_init_cb_table[irq_type].pre_cb = pre_cb;
    __irq_init_cb_table[irq_type].post_cb = post_cb;
    return CODE_SUCCESS;
}


//**** IRQ EVENTS ****//
// void hal_io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler) {
//     gpio_set_irq_enabled_with_callback(pin_num, event_mask, enabled, (gpio_irq_callback_t)handler);
// }

// void hal_io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled) {
//     gpio_set_irq_enabled(pin_num, event_mask, enabled);
// }

#endif