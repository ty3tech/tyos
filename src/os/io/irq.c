#include "t3/io/irq.h"
#include "t3/hal/irq.h"



irq_t *irq_create(int id, irq_type_t type, irq_handler_t handler) {
    irq_t *self = talloc(sizeof(irq_t));
    irq_init(self, id, type, handler);
    return self;
}
    
void irq_init(irq_t *self, int id, irq_type_t type, irq_handler_t handler) {
    self->id = id;
    self->type = type;
    self->handler = handler;
    self->impl = NULL;
    hal_irq_init(self);
}

code_t irq_enable(irq_t *self) {
    return hal_irq_enable(self);
}