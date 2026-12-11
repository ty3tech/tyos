#include "t3/io/pins.h"
#include "t3/io/irq.h"
#include "t3/hal/irq.h"
#include "t3/hal/board.h"
#include "t3/io/cpu.h"
#include "t3/containers/stack.h"


#if OS_CAPS(IO_IRQ)


#ifndef IRQ_EVENT_HANDLER
enqueue_event_handler_t irq_enqueue_event_handler = NULL;
#define IRQ_EVENT_HANDLER irq_enqueue_event_handler
#endif

static stack_t __irq_stack = {0};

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




//******** IRQ_CTRL *********/
code_t irq_ctrl_init(irq_ctrl_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    self->active_irqs = 0;
    self->irq_cnt = BOARD_IRQ_COUNT;
    memset(self->irqs, 0, sizeof(irq_t) * BOARD_IRQ_COUNT);

    return CODE_SUCCESS;
}

static code_t __irq_ctrl_set_irq_active(irq_ctrl_t *self, irq_inst_num_tr irq_num, bool active) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(irq_num < BOARD_IRQ_COUNT, CODE_INVALID_PARAM);

    if (has_flags(self->active_irqs, irq_num) == active) {
        return CODE_NO_CHANGE;
    }

    set_flags(self->active_irqs, irq_num, active);

    set_flags(CPU_CORE_CURRENT->active_irqs, irq_num, active);

    return CODE_SUCCESS;
}

bool irq_ctrl_is_irq_active(irq_ctrl_t *self, irq_inst_num_tr irq_num) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(irq_num < BOARD_IRQ_COUNT, CODE_INVALID_PARAM);
    return has_flags(self->active_irqs, irq_num);
}

bool irq_ctrl_is_any_irq_active(irq_ctrl_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    return self->active_irqs != 0;
}

irq_mask_tr irq_ctrl_get_active_mask(irq_ctrl_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    return self->active_irqs;
}

irq_mask_tr irq_ctrl_get_user_mask(irq_ctrl_t *self) {
    irq_mask_tr mask = 0;
    for (int i = 0; i < self->irq_cnt; i++) {
        irq_t *irq = &self->irqs[i];
        if (has_flags(irq->flags, IRQ_FLAG_USER)) {
            set_flags(mask, i, true);
        }
    }
    return mask;
}

irq_mask_tr irq_ctrl_get_hardware_mask(irq_ctrl_t *self) {
    irq_mask_tr mask = 0;
    for (int i = 0; i < self->irq_cnt; i++) {
        irq_t *irq = &self->irqs[i];
        if (has_flags(irq->flags, IRQ_FLAG_HARDWARE)) {
            set_flags(mask, i, true);
        }
    }
    return mask;
}

WEAK irq_mask_tr hal_irq_get_pending_mask() {
    return BOARD_LOCAL.irq.active_irqs;
}




//******** IRQ *********/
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
    self->enqueue_events = CFG_IO_IRQ_ENQUEUE_EVENTS;

    event_manager_config_t mgr_cfg = EVENT_MANAGER_CONFIG(
        .event_id_type = HASHTABLE_KEY_INT,
        .event_id_size = sizeof(irq_event_t),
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
        } else if (self->type == IRQ_TYPE_SPI) {
            irq_set_event_types(self, IRQ_EVENT_TYPE_TRIGGERED | IRQ_EVENT_TYPE_RX | IRQ_EVENT_TYPE_TX | IRQ_EVENT_TYPE_ERROR);
        } else if (self->type == IRQ_TYPE_I2C) {
            irq_set_event_types(self, IRQ_EVENT_TYPE_TRIGGERED | IRQ_EVENT_TYPE_RX | IRQ_EVENT_TYPE_TX | IRQ_EVENT_TYPE_ERROR);
        } else if (self->type == IRQ_TYPE_UART) {
            irq_set_event_types(self, IRQ_EVENT_TYPE_TRIGGERED | IRQ_EVENT_TYPE_RX | IRQ_EVENT_TYPE_TX | IRQ_EVENT_TYPE_ERROR);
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
    if (FAILURE) {
        set_flags(self->flags, IRQ_FLAG_ENABLED, true);
        self->enabled = true;
        return error(_os_code, "failed to disable irq[%i]", self->inst_num);
    }
    return result;
}

static code_t __hal_irq_set_enabled_all(bool enable) {
    uint8_t success = 0;
    uint8_t fail = 0;

    for (uint8_t i = 0; i < BOARD_LOCAL.irq.irq_cnt; i++) {
        irq_t *irq = &BOARD_LOCAL.irq.irqs[i];
        if (irq->enabled != enable) {
            if (enable) {
                if_try(irq_enable(irq)) {
                    success++;
                } else {
                    fail++;
                }
            } else {
                if_try(irq_disable(irq)) {
                    success++;
                } else {
                    fail++;
                }
            }
        }
    }

    if (success == 0 && fail == 0) {
        return CODE_NO_CHANGE;
    } else if (fail == 0) {
        return CODE_SUCCESS;
    } else if (success == 0) {
        return error(_os_code, "__hal_irq_set_enabled_all: failed to %s any irqs", enable ? "enable" : "disable");
    } else {
        return error(CODE_PARTIAL_SUCCESS, "__hal_irq_set_enabled_all: %u irqs %s, %u failed", success, fail, enable ? "enabled" : "disabled");
    }
}

WEAK code_t hal_irq_disable_all() {
    return __hal_irq_set_enabled_all(false);
}

WEAK code_t hal_irq_enable_all() {
    return __hal_irq_set_enabled_all(true);
}

code_t irq_disable_all() {
    return hal_irq_disable_all();
}

code_t irq_enable_all() {
    return hal_irq_enable_all();
}

// code_t irq_set_enabled(irq_t *self, bool enabled) {
//     if (enabled) {
//         return irq_enable(self);
//     } else {
//         return irq_disable(self);
//     }
// }

code_t irq_priority(irq_t *irq, priority_t new_priority) {
    return hal_irq_set_priority(irq->inst_num, new_priority);
}

code_t irq_emit_event_args(event_t *event, event_args_t *eargs, event_handler_t dispose_callback) {
    validatec(event != NULL && eargs != NULL, CODE_NULL_REF);
    validatec(eargs->sender != NULL, CODE_INVALID_PARAM);

    eargs->state = NULL;
    eargs->return_code = CODE_SUCCESS;
    eargs->result = NULL;
    
    if (IRQ_CONTEXT_ACTIVE) {
        irq_t *current_irq = irq_get_current_active();
        if (current_irq == NULL) {
            return error(CODE_INVALID_STATE, "irq_emit_event_args: no current active irq in irq context");
        }
        
        if (current_irq->enqueue_events) {
            if (irq_enqueue_event_handler != NULL) {
                return irq_enqueue_event_handler(eargs, dispose_callback);
            } else {
                return event_enqueue_args(eargs, dispose_callback);
            }
        }
    }

    event_emit_args(event, eargs);
    if (dispose_callback != NULL) {
        dispose_callback(eargs);
    }
    return CODE_SUCCESS;
}

code_t irq_emit_event(event_t *event, void *sender, void *args, event_handler_t dispose_callback) {
    validatec(event != NULL, CODE_NULL_REF);
    validatec(sender != NULL, CODE_NULL_REF);

    event_args_t eargs = {
        .event = event,
        .sender = sender,
        .args = args,
    };
    return irq_emit_event_args(event, &eargs, dispose_callback);
}

static code_t __irq_raise_event(irq_t *self, void *event_id, void *args, event_handler_t dispose_callback, bool error_if_not_found) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(event_id != NULL, CODE_NULL_REF);
    validatec(args != NULL, CODE_NULL_REF);

    event_args_t eargs = {
        .args = args,
        .sender = self,
        .event = event_manager_get_event(&self->events, event_id),
        .state = NULL
    };

    if (eargs.event == NULL) {
        if (error_if_not_found) {
            // TODO: should this be considered an error? if so it requires the caller to always check if the event is supported first
            // and there is not much harm in allowing it to be a no-op, unless the caller is expecting something to happen
            // and then it doesn't, which could lead to confusion... could add a try_ version that fails gracefully if not found?
            return error(CODE_NOT_FOUND, "irq_raise_event: event not found");
        } else {
            return CODE_NOT_FOUND;
        }
    }

    return irq_emit_event_args(eargs.event, &eargs, dispose_callback);
}

code_t irq_raise_event(irq_t *self, void *event_id, void *args, event_handler_t dispose_callback) {
    return __irq_raise_event(self, event_id, args, dispose_callback, true);
}
    
code_t irq_try_raise_event(irq_t *self, void *event_id, void *args, event_handler_t dispose_callback) {
    return __irq_raise_event(self, event_id, args, dispose_callback, false);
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
    if (has_any_flags(event_types, IRQ_EVENT_TYPE_GPIO)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_GPIO);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_LOW)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_LOW);
    }
    if (has_flags(event_types, IRQ_EVENT_TYPE_HIGH)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_HIGH);
    }
    if (has_any_flags(event_types, IRQ_EVENT_TYPE_EDGE_RISE | IRQ_EVENT_TYPE_EDGE_FALL)) {
        event_manager_add_supported_event(&self->events, &IRQ_EVENT_EDGE_CHANGE);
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

// to be called by the HAL when an IRQ context is entered
code_t irq_begin_active(irq_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    try_fail_seq(
        __irq_ctrl_set_irq_active(&BOARD_LOCAL.irq, self->inst_num, true),
        stack_push(&__irq_stack, self)
    );
    return CODE_SUCCESS;
}

// to be called by the HAL when an IRQ context is exited
code_t irq_end_active(irq_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    code_t result = __irq_ctrl_set_irq_active(&BOARD_LOCAL.irq, self->inst_num, false);
    irq_t *top = stack_peek(&__irq_stack);
    validate_not_null(top);
    validatecsf(top == self, CODE_INVALID_STATE, "irq_end_active: irq being ended is not at the top of the irq stack. got irq[%i], expected irq[%i]", self->inst_num, top != NULL ? top->inst_num : -1);
    stack_pop(&__irq_stack);
    return result;
}

irq_t *irq_get_current_active(void) {
    return stack_peek(&__irq_stack);
}

code_t irq_enqueue_events_set(irq_t *self, bool enqueue) {
    validatec(self != NULL, CODE_NULL_REF);
    if (self->enqueue_events == enqueue) {
        return CODE_NO_CHANGE;
    }
    self->enqueue_events = enqueue;
    return CODE_SUCCESS;
}


static bool __irq_initialized = false;
static void __initialize_irq(void *args) {
    if (__irq_initialized) return;
    __irq_initialized = true;

    stack_config_t cfg = STACK_CONFIG(
        debug_name_init("irq_stack")
        .auto_expand = true,
        .init_capacity = 4,
    );
    if_not_try(stack_init(&__irq_stack, &cfg)) {
        fatal(CODE_UNINITIALIZED, "failed to initialize irq stack");
    }
}

STARTUP_TASK(__initialize_irq, PRIORITY_DEFAULT, NULL);


#endif