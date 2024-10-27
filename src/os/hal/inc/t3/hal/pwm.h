#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"



typedef enum pwmout_result_t {
    PWMOUT_OK,
    PWMOUT_INVALID_PIN,
    PWMOUT_INVALID_FREQUENCY,
    PWMOUT_INVALID_FREQUENCY_ON_PIN,
    PWMOUT_VARIABLE_FREQUENCY_NOT_AVAILABLE,
    PWMOUT_ALL_TIMERS_ON_PIN_IN_USE,
    PWMOUT_ALL_TIMERS_IN_USE,
    PWMOUT_ALL_CHANNELS_IN_USE,
    PWMOUT_INITIALIZATION_ERROR,
} pwmout_result_t;

typedef struct  {
    io_pin_t *pin; // TODO: use output_pin_t?
    uint8_t slice;        // 0-7
    uint8_t ab_channel;   // 0-1: A or B slice channel
    bool variable_frequency;
    uint16_t duty_cycle;
    uint32_t actual_frequency;
    uint16_t top;
    bool is_disposed;
} pwmout_t;


#if HAL_CAPS(PWM_OUT)

extern pwmout_result_t hal_pwm_create(pwmout_t *self, io_pin_t *pin, uint16_t duty, uint32_t frequency, bool variable_frequency);
extern void hal_pwm_set_chan_level(pwmout_t *self, uint16_t compare_count);
extern code_t hal_pwm_set_duty_cycle(pwmout_t *self, uint16_t duty);
extern void hal_pwmout_set_top(pwmout_t *self, uint16_t top);
extern void hal_pwmout_set_frequency(pwmout_t *self, uint32_t frequency);
extern void hal_pwm_deinit(pwmout_t *pwm_out);

#endif