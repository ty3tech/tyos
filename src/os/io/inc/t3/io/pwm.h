#ifdef T3_MOD_IO_PWM

#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/hal/pwm.h"


typedef struct {
    pwmout_t *pwmout;
    pwmout_result_t code;
} pwmout_create_result_t;

#ifdef HAL_CAPS_PWM
void pwm_reset(void);
void pwmout_set_top(pwmout_t *self, uint16_t top);
pwmout_t *pwmout_create(io_pin_t *pin, uint16_t duty, uint32_t frequency, bool variable_frequency, pwmout_result_t* result);
pwmout_result_t pwmout_init(pwmout_t *self, io_pin_t *pin, uint16_t duty, uint32_t frequency, bool variable_frequency);
extern void pwmout_set_duty_cycle(pwmout_t *self, uint16_t duty);
void pwmout_set_frequency(pwmout_t *self, uint32_t frequency);
// enum pwmout_result_t pwmout_allocate(uint8_t slice, uint8_t ab_channel, bool variable_frequency, uint32_t frequency);
void pwmout_dispose(pwmout_t *self);
// void pwmout_free(uint8_t slice, uint8_t ab_channel);
void pwm_never_reset(uint8_t slice, uint8_t ab_channel);
bool pwm_claim_slice_ab_channels(uint8_t slice);
void pwm_release_slice_ab_channels(uint8_t slice);
#endif

#endif