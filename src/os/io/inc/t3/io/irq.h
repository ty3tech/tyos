#pragma once

#include "t3/core.h"
#include "t3/events.h"
#include "t3/hal/irq.h"



irq_t *irq_create(int id, irq_type_t type, irq_handler_t handler);
void irq_init(irq_t *self, int id, irq_type_t type, irq_handler_t handler);
code_t irq_enable(irq_t *self);