#include "t3/io/pins.h"
#include "t3/io/irq.h"
#include "t3/hal/irq.h"


#if OS_CAPS(IO_IRQ)


irq_event_t IRQ_EVENT_TRIGGERED = 1;
irq_event_t IRQ_EVENT_RX = 2;
irq_event_t IRQ_EVENT_TX = 3;
irq_event_t IRQ_EVENT_EDGE_RISE = 4;
irq_event_t IRQ_EVENT_EDGE_FALL = 5;
irq_event_t IRQ_EVENT_HIGH = 6;
irq_event_t IRQ_EVENT_LOW = 7;
irq_event_t IRQ_EVENT_EDGE_CHANGE = 8;
irq_event_t IRQ_EVENT_GPIO = 9;
irq_event_t IRQ_EVENT_DMA_FINISHED = 10;
irq_event_t IRQ_EVENT_ERROR;


irq_t *irq_create(irq_inst_num_tr inst_num, irq_type_t type, irq_handler_tr handler) {
    irq_t *self = mem->alloc(sizeof(irq_t));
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
    self->event_types = IRQ_EVENT_TYPE_NONE;

    event_manager_config_t mgr_cfg = EVENT_MANAGER_CONFIG(
        .event_id_type = HASHTABLE_KEY_INT,
    );

    event_manager_init(&self->events, &mgr_cfg);
    hal_irq_init(self);
}

code_t irq_set_handler(irq_t *self, irq_handler_tr handler) {
    validatec(self != NULL, CODE_NULL_REF);
    
    self->handler = handler;
    return CODE_SUCCESS;
}

code_t irq_enable(irq_t *self) {
    if (self->enabled) {
        return error(CODE_INVALID_STATE, "irq[%i] already enabled", self->inst_num);
    }

    if (self->event_types == IRQ_EVENT_TYPE_NONE) {
        // attempt to set default events based on irq type
        debug("irq[%i] event types not set, attempting to set defaults", self->inst_num);

        if (self->type == IRQ_TYPE_GPIO) {
            irq_set_event_types(self, IRQ_EVENT_TYPE_TRIGGERED | IRQ_EVENT_TYPE_EDGE_CHANGE);
        } else if (self->type == IRQ_TYPE_DMA) {
            irq_set_event_types(self, IRQ_EVENT_TYPE_TRIGGERED | IRQ_EVENT_TYPE_DMA_FINISHED);
        } else {
            warn("irq[%i] event types not set, unable to set defaults", self->inst_num);
        }
    }
    
    self->enabled = true;
    set_flags(self->flags, IRQ_FLAG_ENABLED, true);
    code_t result = hal_irq_enable(self);
    if (self->handler == NULL) {
        // TODO: is it a problem if the handler is still NULL here?
        // some ports may set the handler internally and not expose it to the user,
        // and communicate handlers through events only, for example GPIO irqs on the rp2xxx
        // has an internal handler that is provided the event mask and pin number, 
        // and then emits events through the event manager
        // warn("irq_enable: irq[%i] handler is not set after being enabled", self->inst_num);
    } else {
        // set_flags(self->flags, RP2_IRQ_FLAGS_HANDLER_SET, true); 
    }
    if (FAILURE) {
        self->enabled = false;
        set_flags(self->flags, IRQ_FLAG_ENABLED, false);
    }
    return result;
}

code_t irq_enable_handler(irq_t *self, irq_handler_tr handler) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(handler != NULL, CODE_NULL_REF);

    irq_set_handler(self, handler);
    if_not_try(irq_enable(self)) {
        irq_set_handler(self, NULL);
        return error(_os_code, "failed to enable irq[%i] with handler", self->inst_num);
    }

    return CODE_SUCCESS;
}

code_t irq_disable(irq_t *self) {
    if (!self->enabled) {
        return error(CODE_NO_CHANGE, "irq[%i] already disabled", self->inst_num);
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

// code_t irq_set_enabled(irq_t *self, bool enabled) {
//     if (enabled) {
//         return irq_enable(self);
//     } else {
//         return irq_disable(self);
//     }
// }

code_t irq_priority(irq_t *irq, priority_t new_priority) {
    return hal_irq_set_priority(irq, new_priority);
}

void irq_set_event_types(irq_t *self, irq_event_type_t event_types) {
    self->event_types = event_types;

    event_manager_clear_supported_events(&self->events);

    // Set the supported events based on the event types
    if (has_flags(event_types, IRQ_EVENT_TYPE_TRIGGERED)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_TRIGGERED);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_RX)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_RX);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_TX)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_TX);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_LOW)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_LOW);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_HIGH)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_HIGH);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_EDGE_RISE)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_EDGE_RISE);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_EDGE_FALL)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_EDGE_FALL);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_DMA_FINISHED)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_DMA_FINISHED);
    }
}

#endif