#include "t3/io/pins.h"
#include "t3/io/irq.h"
#include "t3/hal/irq.h"


irq_event_t IRQ_EVENT_TRIGGERED = 1;
irq_event_t IRQ_EVENT_RX = 2;
irq_event_t IRQ_EVENT_TX = 3;
irq_event_t IRQ_EVENT_EDGE_RISE = 4;
irq_event_t IRQ_EVENT_EDGE_FALL = 5;
irq_event_t IRQ_EVENT_HIGH = 6;
irq_event_t IRQ_EVENT_LOW = 7;
irq_event_t IRQ_EVENT_EDGE_CHANGE = 8;
irq_event_t IRQ_EVENT_ERROR;


irq_t *irq_create(irq_inst_num_tr inst_num, irq_type_t type, irq_handler_tr handler) {
    irq_t *self = talloc(sizeof(irq_t));
    irq_init(self, inst_num);
    self->type = type;
    self->handler = handler;
    return self;
}

void irq_init(irq_t *self, irq_inst_num_tr inst_num) {
    self->enabled = false;
    self->inst_num = inst_num;
    self->type = IRQ_TYPE_UNKNOWN;
    self->handler = NULL;
    self->impl = NULL;
    self->priority = PRIORITY_MIN;
    self->flags = IRQ_FLAG_NONE;
    event_manager_init(&self->events, HASHTABLE_KEY_INT);
    hal_irq_init(self);
}

code_t irq_enable(irq_t *self, irq_handler_tr handler) {
    if (self->enabled) {
        return error(CODE_INVALID_STATE, "irq[%i] already enabled", self->inst_num);
    }
    self->enabled = true;
    set_flags(self->flags, IRQ_FLAG_ENABLED, true);
    code_t result = hal_irq_enable(self, handler);
    if (result != CODE_SUCCESS) {
        self->enabled = false;
        set_flags(self->flags, IRQ_FLAG_ENABLED, false);
    }
    return result;
}

code_t irq_disable(irq_t *self) {
    if (!self->enabled) {
        return error(CODE_INVALID_STATE, "irq[%i] already disabled", self->inst_num);
    }
    self->enabled = false;
    set_flags(self->flags, IRQ_FLAG_ENABLED, false);
    code_t result = hal_irq_disable(self);
    if (result != CODE_SUCCESS) {
        set_flags(self->flags, IRQ_FLAG_ENABLED, true);
        self->enabled = true;
    }
    return result;
}

code_t irq_priority(irq_t *irq, priority_t new_priority) {
    return hal_irq_set_priority(irq, new_priority);
}


//** IRQ **//
// TODO: get rid of these (from controls.c)
#ifdef HAL_CAPS_IRQ
// void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler) {
//     hal_io_irq_configure(pin_num, event_mask, enabled, handler);
// }

// void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled) {
//     io_irq_set_enabled(pin_num, event_mask, enabled);
// }
#endif