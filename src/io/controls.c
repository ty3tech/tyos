#include "t3/controls.h"


void *invoke(bound_func_t *func, ...) {
    va_list valist;
    va_start(valist, func);
    func->delegate(func->owner, valist);
    va_end(valist);
}

float pot_get_value(pot_ctrl_t *self) {
    return input_adc_get_value(self->input);
}

pot_ctrl_t *pot_init(pot_ctrl_t *self, input_adc_t *input, vector2_t *range) {
    self->input = input;
    if (range != NULL) {
        self->range.x = range->x;
        self->range.y = range->y;
    } else {
        self->range.x = 0;
        self->range.y = 1;
    }
    self->get_value.owner = self;
    self->get_value.invoke = &pot_get_value;
    return self;
}

bool sw2_get_value(sw2_ctrl_t *self) {
    return input_pin_get_active(self->input);
}

sw2_ctrl_t *sw2_init(sw2_ctrl_t *self, input_pin_t *input) {
    self->input = input;
    self->get_value.owner = self;
    self->get_value.invoke = &sw2_get_value;
    return self;
}