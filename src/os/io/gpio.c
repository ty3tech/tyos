#include "t3/io/gpio.h"
#include "t3/core/mem.h"


#if OS_CAPS(IO_GPIO)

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

io_pin_t *gpio_ctrl_get_pin(gpio_ctrl_t *self, inst_num_t pin_num, pin_num_scheme_t scheme) {
    for (int i = 0; i < self->pin_cnt; i++) {
        if (pin_nums_equals(&self->pins[i].pin_nums, pin_num, scheme)) {
            return &self->pins[i];
        }
    }
    error(CODE_NOT_FOUND, "gpio_ctrl_get_pin: pin %i not found", pin_num);
    return NULL;
}

io_pin_t *gpio_ctrl_claim_pin(gpio_ctrl_t *self, inst_num_t pin_num, pin_num_scheme_t scheme) {
    io_pin_t *pin = gpio_ctrl_get_pin(self, pin_num, scheme);
    
    if (pin == NULL) {
        return NULL;
    }

    inst_num_t claim_id = pin_nums_get_pin(&pin->pin_nums, PIN_NUM_SCHEME_DEFAULT);
    
    // auto-adjust from GPIO number to pin index
    if (hw_claims_is_claimed(&self->claims, claim_id)) {
        return NULL;
    }
    if (hw_claims_try(&self->claims, claim_id, true)) {
        return pin;
    }
    return NULL;
}

bool gpio_ctrl_try_claim_pin(gpio_ctrl_t *self, inst_num_t pin_num, pin_num_scheme_t scheme, io_pin_t **pin_out) {
    io_pin_t *pin = gpio_ctrl_get_pin(self, pin_num, scheme);
    
    if (pin == NULL) {
        return NULL;
    }

    inst_num_t claim_id = pin_nums_get_pin(&pin->pin_nums, PIN_NUM_SCHEME_DEFAULT);
    
    if (hw_claims_try(&self->claims, claim_id, true)) {
        if (pin_out != NULL) {
            *pin_out = pin;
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

#endif