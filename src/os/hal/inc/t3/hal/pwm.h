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
    inst_num_t inst_num; // Instance number of the PWM output
    io_pin_t *pin; // TODO: use output_pin_t?
    uint8_t slice;        // 0-7
    uint8_t ab_channel;   // 0-1: A or B slice channel
    bool variable_frequency;
    float duty_cycle;
    uint32_t requested_frequency;
    uint32_t actual_frequency;
    uint16_t top;
    bool is_enabled; // Whether the PWM is enabled or not
    bool is_disposed;
} pwmout_t;

typedef struct {
    float duty;
    uint32_t frequency;
    bool variable_frequency;
    io_pin_t *pin; // pin with which to create the PWM output
    bool is_enabled; // Whether the PWM starts enabled or not
    // Whether to activate the PWM output immediately after configuration.
    // A pin must be set and valid for this to work.
    bool activate; 
} pwmout_config_t;
#define PWMOUT_CONFIG_DEFAULTS \
    .duty = 0.5f, \
    .frequency = 1000, \
    .variable_frequency = false, \
    .pin = NULL, \
    .is_enabled = true, \
    .activate = true
#define PWMOUT_CONFIG(...) CONFIG(pwmout_config_t, PWMOUT_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))

typedef struct {
    hw_claims_t claims;
    pwmout_t outputs[BOARD_PWMOUT_COUNT];
    // TODO: pwmin_t inputs[BOARD_PWMOUT_COUNT];
} pwm_ctrl_t;



#if HAL_CAPS(PWM_OUT)

extern pwmout_result_t hal_pwm_init(pwmout_t *self);
extern void hal_pwm_set_chan_level(pwmout_t *self, uint16_t compare_count);
extern code_t hal_pwm_set_duty_cycle(pwmout_t *self, float duty);
extern void hal_pwmout_set_top(pwmout_t *self, uint16_t top);
extern void hal_pwmout_set_frequency(pwmout_t *self, uint32_t frequency);
extern code_t hal_pwmout_set_enabled(pwmout_t *self, bool enabled);
extern void hal_pwm_dispose(pwmout_t *pwm_out);

#endif