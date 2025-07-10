
#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/hal/pwm.h"


#if OS_CAPS(IO_PWM_OUT)

code_t pwm_ctrl_init(pwm_ctrl_t *self);

void pwm_reset(void);
void pwmout_set_top(pwmout_t *self, uint16_t top);
code_t pwmout_create(inst_num_t inst_num, pwmout_config_t *config, pwmout_result_t* result);
code_t pwmout_init(pwmout_t *self, inst_num_t inst_num, pwmout_config_t *config, pwmout_result_t* result);
bool pwmout_is_configured(pwmout_t *self);
code_t pwmout_set_enabled(pwmout_t *self, bool enabled);
code_t pwmout_configure(pwmout_t *self, pwmout_config_t *config, pwmout_result_t *out_result);
code_t pwmout_set_duty_cycle(pwmout_t *self, float duty);
code_t pwmout_set_frequency(pwmout_t *self, uint32_t frequency);
// enum pwmout_result_t pwmout_allocate(uint8_t slice, uint8_t ab_channel, bool variable_frequency, uint32_t frequency);
void pwmout_dispose(pwmout_t *self);
// void pwmout_free(uint8_t slice, uint8_t ab_channel);
void pwm_never_reset(uint8_t slice, uint8_t ab_channel);
bool pwm_claim_slice_ab_channels(uint8_t slice);
void pwm_release_slice_ab_channels(uint8_t slice);

#endif