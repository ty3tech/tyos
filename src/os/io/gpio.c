#include "t3/io/gpio.h"
#include "t3/core/mem.h"


#if OS_CAPS(IO_GPIO)

static inst_num_t __get_pin_claim_id(io_pin_t *pin) {
    if (pin == NULL) {
        return INST_NUM_INVALID;
    }

    // TODO: normalize on which pin number scheme to use to store the actual claim
    inst_num_t claim_id = pin_nums_get_pin(&pin->pin_nums, PIN_NUM_SCHEME_BOARD);
    return claim_id;
}

code_t gpio_ctrl_init(gpio_ctrl_t *self, inst_num_t pin_cnt, io_pin_t *pins) {
    self->vref = BOARD_GPIO_VREF;
    self->pin_cnt = pin_cnt;

    if (pins == NULL) {
        self->pins = MALLOC0(sizeof(io_pin_t) * pin_cnt);
    } else {
        self->pins = pins;
    }
    try_fail(hw_claims_init(&self->claims, 0, pin_cnt));
    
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
    inst_num_t claim_id = __get_pin_claim_id(pin);

    if (claim_id == INST_NUM_INVALID) {
        error(CODE_INVALID_PARAM, "failed to create claim_id for pin_num: %i", pin_num);
        return NULL;
    }
    
    // auto-adjust from GPIO number to pin index
    if (hw_claims_try(&self->claims, claim_id, true)) {
        return pin;
    } else {
        error(CODE_CLAIM_FAIL, "pin %i is already claimed", pin_num);
    }
    return NULL;
}

bool gpio_ctrl_try_claim_pin(gpio_ctrl_t *self, inst_num_t pin_num, pin_num_scheme_t scheme, io_pin_t **pin_out) {
    io_pin_t *pin = gpio_ctrl_get_pin(self, pin_num, scheme);
    
    if (pin == NULL) {
        return NULL;
    }

    // normalize on which pin number scheme to use to store the actual claim
    inst_num_t claim_id = pin_nums_get_pin(&pin->pin_nums, PIN_NUM_SCHEME_BOARD);
    
    if (hw_claims_try(&self->claims, claim_id, true)) {
        if (pin_out != NULL) {
            *pin_out = pin;
        }
        return true;
    }
    return false;
}

bool gpio_ctrl_release_pin(gpio_ctrl_t *self, io_pin_t *pin) {
    if_try(hw_claims_try(&self->claims, pin->pin_num, false)) {
        io_pin_reset(pin);
        return true;
    }
    return false;
}

code_t gpio_ctrl_deinit(gpio_ctrl_t *self) {
    // TODO: release all pins
    hw_claims_dispose(&self->claims);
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