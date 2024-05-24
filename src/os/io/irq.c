#include "t3/io/pins.h"
#include "t3/io/irq.h"
#include "t3/hal/irq.h"



irq_t *irq_create(int id, irq_type_t type, irq_handler_t handler) {
    irq_t *self = talloc(sizeof(irq_t));
    irq_init(self, id, type, handler);
    return self;
}
    
void irq_init(irq_t *self, int id, irq_type_t type, irq_handler_t handler) {
    self->enabled = false;
    self->id = id;
    self->type = type;
    self->handler = handler;
    self->impl = NULL;
    self->priority = 0;
    event_init(&self->on_trigger);
    hal_irq_init(self);
}

code_t irq_enable(irq_t *self) {
    return hal_irq_enable(self);
}

code_t irq_disable(irq_t *self) {
    return hal_irq_disable(self);
}



//** IRQ **//
// TODO: get rid of these (from controls.c)
#ifdef HAL_CAPS_IRQ
void io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler) {
    hal_io_irq_configure(pin_num, event_mask, enabled, handler);
}

void io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled) {
    io_irq_set_enabled(pin_num, event_mask, enabled);
}
#endif