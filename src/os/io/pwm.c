
#include "t3/io/pwm.h"
#include "t3/core/mem.h"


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

pwmout_t *pwmout_create(io_pin_t *pin, uint16_t duty, uint32_t frequency, bool variable_frequency, pwmout_result_t* result) {
    pwmout_t *self = mem->alloc(sizeof(pwmout_t));
    *result = pwmout_init(self, pin, duty, frequency, variable_frequency);
    return self;
}

pwmout_result_t pwmout_init(pwmout_t *self, io_pin_t *pin, uint16_t duty, uint32_t frequency, bool variable_frequency) {
    return hal_pwm_create(self, pin, duty, frequency, variable_frequency);
}

// TODO: move more of this logic out of the hal
code_t pwmout_set_duty_cycle(pwmout_t *self, uint16_t duty) {
    code_t result = hal_pwm_set_duty_cycle(self, duty);

    if (result == CODE_SUCCESS) {
        self->duty_cycle = duty;
    }

    return result;
}

bool pwmout_deinited(pwmout_t *self) {
    return self == NULL || self->is_disposed == true;
}

void pwmout_dispose(pwmout_t *self) {
    if (pwmout_deinited(self)) {
        return;
    }
    hal_pwm_deinit(self);
    // reset_pin_number(self->pin);
    self->pin = NULL;
}

#endif