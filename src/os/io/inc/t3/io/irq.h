#pragma once

#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/io/pins.h"
#include "t3/hal/irq.h"


#if OS_CAPS(IO_IRQ)

#ifndef irq_mask_tr
typedef unsigned int irq_mask_t;
#define irq_mask_tr irq_mask_t
#endif


#define IRQ_PRIORITY_USER_MAX (PRIORITY_MAX / 2)
#define IRQ_PRIORITY_USER_MIN PRIORITY_MIN
#define IRQ_PRIORITY_USER_DEF (IRQ_PRIORITY_USER_MAX / 2)
#define IRQ_PRIORITY_HW_MAX PRIORITY_MAX
#define IRQ_PRIORITY_HW_MIN (IRQ_PRIORITY_USER_MAX + 1)
#define IRQ_PRIORITY_HW_DEF (IRQ_PRIORITY_HW_MIN + (IRQ_PRIORITY_HW_MAX - IRQ_PRIORITY_HW_MIN) / 2)


irq_t *irq_create(inst_num_t inst_num, irq_type_t type, irq_handler_tr handler);
void irq_init(irq_t *self, inst_num_t inst_num);
void irq_set_event_types(irq_t *self, irq_event_type_t event_types);
code_t irq_set_handler(irq_t *self, irq_handler_tr handler);
code_t irq_enable_handler(irq_t *self, irq_handler_tr handler);
code_t irq_enable(irq_t *self);
code_t irq_disable(irq_t *self);
// code_t irq_set_enabled(irq_t *self, bool enabled);
code_t irq_priority(irq_t *irq, priority_t new_priority);


// TODO: get rid of these (from controls.c)
// void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
// void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);

#endif