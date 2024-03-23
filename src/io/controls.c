#include "t3/controls.h"


//**** BUTTON ****//
bool __btn_get_pressed(void *owner) {
    btn_ctrl_t *self = owner;
    return self->input->is_active.get(self->input);
}

btn_ctrl_t *btn_init(btn_ctrl_t *self, io_pin_t *pin, bool active_high, bool use_irq) {
    pin->active_high = active_high;
    self->input = pin;
    self->is_pressed.owner = self;
    self->is_pressed.invoke = &__btn_get_pressed;

    event_subscribe(&self->pressed, NULL, NULL);
    if (use_irq) {
        //user_irq_claim_unused()
    }
    return self;
}

float invoke_ctrl_pot(bound_func_pot_t *bfunc) {
    return bfunc->invoke(bfunc->owner);
}

float pot_get_value(pot_ctrl_t *self) {
    if (self->alg != NULL) {
        return self->range.x + ((self->range.y - self->range.x) * algf_calc(self->alg, input_adc_get_value(self->input)));    
    } else {
        return self->range.x + ((self->range.y - self->range.x) * input_adc_get_value(self->input));    
    }
}

pot_ctrl_t *pot_init(pot_ctrl_t *self, input_adc_t *input, float min, float max, algf_t *alg) {
    self->input = input;
    self->alg = alg;
    // if (range != NULL) {
    //     self->range.x = range->x;
    //     self->range.y = range->y;
    // } else {
    //     self->range.x = 0;
    //     self->range.y = 1;
    // }
    self->range.x = min;
    self->range.y = max;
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