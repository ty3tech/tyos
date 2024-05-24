#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
// TODO: hal shouldn't be allowed to reference core directly



typedef enum {
    IRQ_TYPE_UART_RX,
    IRQ_TYPE_UART_TX,
    IRQ_TYPE_SPI_RX,
    IRQ_TYPE_I2C_RX,
    IRQ_TYPE_GPIO,
    IRQ_TYPE_ADC,
    IRQ_TYPE_DAC,
    IRQ_TYPE_DMA,
} irq_type_t;

typedef void(*irq_handler_t)(void);
typedef unsigned int irq_id_t;
typedef unsigned char irq_priority_t;

typedef struct __irq {
    irq_id_t id;
    irq_type_t type;
    bool enabled;
    irq_priority_t priority;
    irq_handler_t handler;
    impl_t impl;
    // TODO: hal shouldn't be allowed to reference core directly
    struct __event_t on_trigger;
} irq_t;


#ifdef HAL_CAPS_IRQ

extern void hal_irq_init(struct __irq *self);
extern code_t hal_irq_enable(struct __irq *self);
extern code_t hal_irq_disable(irq_t *self);

// TODO: these should just be GPIO events using the same type system as other irq
extern void hal_io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
extern void hal_io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);

#endif