#include "t3/io/gpio.h"
#include "t3/core/mem.h"


code_t gpio_ctrl_init(gpio_ctrl_t *self, inst_num_t pin_cnt, io_pin_t *pins) {
    self->pin_cnt = pin_cnt;

    if (pins == NULL) {
        self->pins = mem->alloc0(sizeof(io_pin_t) * pin_cnt);
    } else {
        self->pins = pins;
    }
    hw_claims_reset(&self->claims);
    self->claims.min_allowed = 0;
    self->claims.max_allowed = pin_cnt;
    return CODE_SUCCESS;
}

io_pin_t *gpio_ctrl_get_pin(gpio_ctrl_t *self, inst_num_t pin_num) {
    pin_num--;
    if (pin_num >= self->pin_cnt) {
        return NULL;
    }
    return &self->pins[pin_num];
}

io_pin_t *gpio_ctrl_claim_pin(gpio_ctrl_t *self, inst_num_t pin_num) {
    // auto-adjust from GPIO number to pin index
    pin_num--;
    if (hw_claims_is_claimed(&self->claims, pin_num)) {
        return NULL;
    }
    if (pin_num >= self->pin_cnt) {
        return NULL;
    }
    if (hw_claims_try(&self->claims, pin_num, true)) {
        return &self->pins[pin_num];
    }
    return NULL;
}

bool gpio_ctrl_try_claim_pin(gpio_ctrl_t *self, inst_num_t pin_num, io_pin_t **pin_out) {
    pin_num--;
    if (hw_claims_try(&self->claims, pin_num, true)) {
        if (pin_out != NULL) {
            *pin_out = &self->pins[pin_num];
        }
        return true;
    }
    return false;
}

bool gpio_ctrl_release_pin(gpio_ctrl_t *self, io_pin_t *pin) {
    return hw_claims_try(&self->claims, pin->pin_num, false);
}

code_t gpio_ctrl_deinit(gpio_ctrl_t *self) {
    // TODO: release all pins
    hw_claims_reset(&self->claims);
    for (int i = 0; i < self->pin_cnt; i++) {
        if (self->pins[i].dispose != NULL) {
            self->pins[i].dispose(&self->pins[i]);
        }
    }
    // could be allocated
    mem->try_free(self->pins);
    return CODE_SUCCESS;
}
