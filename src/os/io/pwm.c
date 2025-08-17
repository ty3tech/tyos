
#include "t3/io/pwm.h"
#include "t3/core/mem.h"
#include "t3/io/gpio.h"


// Per the RP2040 datasheet:
//
// "A CC value of 0 will produce a 0% output, i.e. the output signal
// is always low. A CC value of TOP + 1 (i.e. equal to the period, in
// non-phase-correct mode) will produce a 100% output. For example, if
// TOP is programmed to 254, the counter will have a period of 255
// cycles, and CC values in the range of 0 to 255 inclusive will
// produce duty cycles in the range 0% to 100% inclusive."
//
// So 65534 should be the maximum top value, and we'll set CC to be TOP+1 as appropriate.


#if OS_CAPS(IO_PWM_OUT)



code_t pwm_ctrl_init(pwm_ctrl_t *self) {
    hw_claims_init(&self->claims, 0, BOARD_PWMOUT_COUNT - 1);
    
    for (slen_t i = 0; i < BOARD_PWMOUT_COUNT; i++) {
        pwmout_t *pwm_out = &self->outputs[i];
        try(pwmout_init(pwm_out, i));
    }
    return CODE_SUCCESS;
}




static bool __pwmout_is_disposed(pwmout_t *self) {
    return self == NULL || self->is_disposed == true;
}

/* previous function signature:
   pwmout_t *pwmout_create(io_pin_t *pin, uint16_t duty, uint32_t frequency, bool variable_frequency, pwmout_result_t* result);
*/
code_t pwmout_create(inst_num_t inst_num) {
    pwmout_t *self = MALLOC(sizeof(pwmout_t));
    validate_alloc(self);

    code_t result = pwmout_init(self, inst_num);

    if (FAILURE) {
        FREE(self);
    }

    return result;
}

code_t pwmout_init(pwmout_t *self, inst_num_t inst_num) {    
    self->inst_num = inst_num;
    self->is_disposed = false;
    self->pin = NULL;
    self->slice = 0;
    self->ab_channel = 0;
    self->variable_frequency = false;
    self->duty_cycle = 0.0f;
    self->requested_frequency = 0;
    self->actual_frequency = 0;
    self->top = 0;
    self->is_enabled = true; // Default to enabled

    return CODE_SUCCESS;
}

bool pwmout_is_configured(pwmout_t *self) {
    if (__pwmout_is_disposed(self)) {
        return false;
    }
    return self->pin != NULL && self->actual_frequency > 0 && self->duty_cycle >= 0.0f && self->duty_cycle <= 1.0f;
}

code_t pwmout_set_pin(pwmout_t *self, io_pin_t *pin, pwmout_result_t *out_result) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(pin != NULL, CODE_INVALID_PARAM);

    if (__pwmout_is_disposed(self)) {
        return error(CODE_DISPOSED, "pwmout_set_pin: pwmout is disposed");
    }

    if (self->pin == pin) {
        return CODE_NO_CHANGE;
    }

    self->pin = pin;

    // Reconfigure the PWM output with the new pin.
    return pwmout_activate(self, out_result);
}

code_t pwmout_configure(pwmout_t *self, pwmout_config_t *config, pwmout_result_t *out_result) {
    if (__pwmout_is_disposed(self)) {
        return error(CODE_DISPOSED, "pwmout_configure: pwmout is disposed");
    }

    validatec(self != NULL, CODE_NULL_REF);
    validatec(config != NULL, CODE_INVALID_PARAM);

    self->pin = config->pin;
    self->duty_cycle = config->duty;
    self->variable_frequency = config->variable_frequency;
    self->is_enabled = config->is_enabled;
    self->requested_frequency = config->frequency;

    if (config->activate) {
        if (self->pin != NULL) {
            pwmout_result_t pwm_result;
            code_t result = pwmout_activate(self, &pwm_result);

            if (out_result != NULL) {
                *out_result = pwm_result;
            }

            if (pwm_result != PWMOUT_OK) {
                return error(CODE_INIT_FAIL, "pwmout_init: failed to create PWM output: %d", pwm_result);
            }
        } else {
            return error(CODE_INVALID_PARAM, "pwmout_configure: pin must be set before activating PWM output");
        }
    }
    
    return CODE_SUCCESS;
}

code_t pwmout_activate(pwmout_t *self, pwmout_result_t *out_result) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->pin != NULL, CODE_INVALID_PARAM);

    if (__pwmout_is_disposed(self)) {
        return error(CODE_DISPOSED, "pwmout_activate: pwmout is disposed");
    }

    if (!self->is_enabled) {
        warn("pwmout_activate: pwmout is not enabled");
    }

    pwmout_result_t pwm_result = hal_pwm_init(self);
    if (out_result != NULL) {
        *out_result = pwm_result;
    }

    if (pwm_result != PWMOUT_OK) {
        return error(CODE_INIT_FAIL, "pwmout_init: failed to create PWM output: %d", pwm_result);
    }

    return CODE_SUCCESS;
}

code_t pwmout_set_enabled(pwmout_t *self, bool enabled) {
    validatec(self != NULL, CODE_NULL_REF);

    if (self->is_enabled == enabled) {
        return CODE_NO_CHANGE;
    }
    
    if (!pwmout_is_configured(self)) {
        return error(CODE_DISPOSED, "pwmout_set_enabled: pwmout is not configured");
    }

    try_fail(hal_pwmout_set_enabled(self, enabled));
    self->is_enabled = enabled;
    return CODE_SUCCESS;
}

code_t pwmout_set_frequency(pwmout_t *self, uint32_t frequency) {
    validatec(self != NULL, CODE_NULL_REF);

    if (self->actual_frequency == frequency) {
        return CODE_NO_CHANGE; // No change
    }

    if (!pwmout_is_configured(self)) {
        return error(CODE_DISPOSED, "pwmout_set_frequency: pwmout is not configured");
    }

    hal_pwmout_set_frequency(self, frequency);

    return CODE_SUCCESS;
}

// TODO: move more of this logic out of the hal
code_t pwmout_set_duty_cycle(pwmout_t *self, float duty) {
    code_t result = hal_pwm_set_duty_cycle(self, duty);

    if (result == CODE_SUCCESS) {
        self->duty_cycle = duty;
    }

    return result;
}

void pwmout_dispose(pwmout_t *self) {
    if (__pwmout_is_disposed(self)) {
        return;
    }

    if (self->pin != NULL) {
        if (self->pin->gpio != NULL) {
            gpio_ctrl_release_pin(self->pin->gpio, self->pin);
            self->pin = NULL;
        } else {
            // If the pin is not controlled by a GPIO controller, we cannot release it.
            // This might happen if the pin was not properly initialized or if it was
            // created without a GPIO controller.
            warn("pwmout_dispose: pin is not controlled by a GPIO controller");
        }
        self->pin = NULL;
    }
    
    hal_pwm_dispose(self);
    self->is_disposed = true;
}

#endif