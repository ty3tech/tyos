#pragma once

#include "t3/core.h"
#include "t3/events.h"
#include "t3/io/pins.h"
#include "t3/hal/irq.h"


#ifdef HAL_CAPS_IRQ

#ifndef irq_mask_tr
typedef unsigned int irq_mask_t;
#define irq_mask_tr irq_mask_t
#endif


#define IRQ_USER_MAX_PRIORITY (PRIORITY_MAX / 2)
#define IRQ_USER_MIN_PRIORITY PRIORITY_MIN
#define IRQ_USER_DEF_PRIORITY (IRQ_USER_MAX_PRIORITY / 2)
#define IRQ_HW_MAX_PRIORITY PRIORITY_MAX
#define IRQ_HW_MIN_PRIORITY (IRQ_USER_MAX_PRIORITY + 1)
#define IRQ_HW_DEF_PRIORITY (IRQ_HW_MIN_PRIORITY + (IRQ_HW_MAX_PRIORITY - IRQ_HW_MIN_PRIORITY) / 2)


irq_t *irq_create(inst_num_t inst_num, irq_type_t type, irq_handler_tr handler);
void irq_init(irq_t *self, inst_num_t inst_num);
code_t irq_enable(irq_t *self, irq_handler_tr handler);
code_t irq_disable(irq_t *self);
code_t irq_priority(irq_t *irq, priority_t new_priority);


// TODO: get rid of these (from controls.c)
void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);

#endif