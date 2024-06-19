#pragma once

#include "t3/core.h"
#include "t3/events.h"
#include "t3/io/pins.h"
#include "t3/hal/irq.h"


#ifdef HAL_CAPS_IRQ

irq_t *irq_create(inst_num_t inst_num, irq_type_t type, irq_handler_tr handler);
void irq_init(irq_t *self, inst_num_t inst_num);
code_t irq_enable(irq_t *self, irq_handler_tr handler);
code_t irq_disable(irq_t *self);


// TODO: get rid of these (from controls.c)
void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);

#endif