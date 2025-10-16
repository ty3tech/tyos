#pragma once

#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/io/pins.h"
#include "t3/hal/irq.h"


#if OS_CAPS(IO_IRQ)


// if set, events are enqueued to the OS event queue instead of being emitted directly
// this is generally safer, but adds some latency and overhead
// it also means that irq events are processed in the main thread context instead of the irq context
// which may or may not be desirable depending on the use case
#define CFG_IO_IRQ_ENQUEUE_EVENTS 1


#define IRQ_PRIORITY_USER_MAX (PRIORITY_MAX / 2)
#define IRQ_PRIORITY_USER_MIN PRIORITY_MIN
#define IRQ_PRIORITY_USER_DEF (IRQ_PRIORITY_USER_MAX / 2)
#define IRQ_PRIORITY_HW_MAX PRIORITY_MAX
#define IRQ_PRIORITY_HW_MIN (IRQ_PRIORITY_USER_MAX + 1)
#define IRQ_PRIORITY_HW_DEF (IRQ_PRIORITY_HW_MIN + (IRQ_PRIORITY_HW_MAX - IRQ_PRIORITY_HW_MIN) / 2)

#define IRQ_CONTEXT_ACTIVE (irq_ctrl_is_any_irq_active(&BOARD_LOCAL.irq))
#define IRQ_CURRENT (irq_get_current_active())

extern enqueue_event_handler_t irq_enqueue_event_handler;

irq_t *irq_create(inst_num_t inst_num, irq_type_t type, irq_handler_tr handler);
void irq_init(irq_t *self, inst_num_t inst_num);
void irq_set_event_types(irq_t *self, irq_event_type_t event_types);
code_t irq_set_handler(irq_t *self, irq_handler_tr handler);
code_t irq_enable_handler(irq_t *self, irq_handler_tr handler);
// raise an IRQ event. if the event is not found (or subscribed to) an error is raised
code_t irq_raise_event(irq_t *self, void *event_id, void *args, event_handler_t dispose_callback);
// safely try raise an IRQ event, but do not error if the event is not found
code_t irq_try_raise_event(irq_t *self, void *event_id, void *args, event_handler_t dispose_callback);
// emit an event from a potential IRQ context. if in an IRQ context and CFG_IO_IRQ_ENQUEUE_EVENTS is set, the event will be enqueued
// otherwise it will be emitted directly
code_t irq_emit_event(event_t *event, void *sender, void *args, event_handler_t dispose_callback);
// emit event_args from a potential IRQ context. if in an IRQ context and CFG_IO_IRQ_ENQUEUE_EVENTS is set, the event will be enqueued
// otherwise it will be emitted directly
code_t irq_emit_event_args(event_t *event, event_args_t *eargs, event_handler_t dispose_callback);
code_t irq_enable(irq_t *self);
code_t irq_disable(irq_t *self);
code_t irq_disable_all();
code_t irq_enable_all();
// to be called by the HAL when an IRQ context is entered
code_t irq_begin_active(irq_t *self);
// to be called by the HAL when an IRQ context is exited
code_t irq_end_active(irq_t *self);
// get the currently active IRQ (top of the IRQ stack) or NULL if none are active
irq_t *irq_get_current_active(void);
// set whether events are enqueued/deferred or emitted directly
code_t irq_enqueue_events_set(irq_t *self, bool enqueue);
code_t irq_priority(irq_t *irq, priority_t new_priority);
bool irq_is_pending(irq_t *self);


code_t irq_ctrl_init(irq_ctrl_t *self);
code_t irq_ctrl_set_irq_active(irq_ctrl_t *self, irq_inst_num_tr irq_mask, bool active);
bool irq_ctrl_is_irq_active(irq_ctrl_t *self, irq_inst_num_tr irq_num);
bool irq_ctrl_is_any_irq_active(irq_ctrl_t *self);
irq_mask_tr irq_ctrl_get_user_mask(irq_ctrl_t *self);
irq_mask_tr irq_ctrl_get_hardware_mask(irq_ctrl_t *self);

// TODO: get rid of these (from controls.c)
// void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
// void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);

#endif