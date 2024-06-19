#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
// TODO: hal shouldn't be allowed to reference core directly



typedef enum {
    IRQ_TYPE_UNKNOWN,
    IRQ_TYPE_UART,
    IRQ_TYPE_SPI,
    IRQ_TYPE_QSPI,
    IRQ_TYPE_I2C,
    IRQ_TYPE_GPIO,
    IRQ_TYPE_ADC,
    IRQ_TYPE_DAC,
    IRQ_TYPE_DMA,
    IRQ_TYPE_TIMER,
    IRQ_TYPE_RTC,
    IRQ_TYPE_CLOCK,
    IRQ_TYPE_WATCHDOG,
    IRQ_TYPE_PWM,
    IRQ_TYPE_USB,
    IRQ_TYPE_CAN,
    IRQ_TYPE_ETH,
    IRQ_TYPE_XIP, // execute-in-place hardware
    IRQ_TYPE_PIO, // rp2040 specific
    IRQ_TYPE_USER,
} irq_type_t;

typedef ptr_t irq_event_t;


extern const irq_event_t IRQ_EVENT_TRIGGERED;
extern const irq_event_t IRQ_EVENT_RX;
extern const irq_event_t IRQ_EVENT_TX;

#ifndef irq_inst_num_tr
#define irq_inst_num_tr inst_num_t
#endif

#ifndef irq_handler_tr
typedef void(*irq_handler_t)(void);
#define irq_handler_tr irq_handler_t
#endif


typedef struct __irq {
    // TODO: hal shouldn't be allowed to reference core directly
#ifdef irq_flags_tr
    irq_flags_tr flags;
#endif
    event_t on_trigger;
    void *events;
    irq_inst_num_tr inst_num;
    irq_type_t type;
    bool enabled; // status? 
    priority_t priority;
    irq_handler_tr handler;
    impl_t impl;
} irq_t;


#ifdef HAL_CAPS_IRQ

extern code_t hal_irq_init(struct __irq *self);
extern code_t hal_irq_enable(struct __irq *self, irq_handler_tr handler);
extern code_t hal_irq_disable(irq_t *self);

// TODO: these should just be GPIO events using the same type system as other irq
extern void hal_io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
extern void hal_io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);

#endif