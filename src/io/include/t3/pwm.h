#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "t3/core.h"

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

typedef struct {
    uint pin;
    uint8_t slice;        // 0-7
    uint8_t ab_channel;   // 0-1: A or B slice channel
    bool variable_frequency;
    uint16_t duty_cycle;
    uint32_t actual_frequency;
    uint16_t top;
    bool is_disposed;
} pwmio_pwmout_obj_t;

typedef struct {
    pwmio_pwmout_obj_t *pwm;
    pwmout_result_t code;
} pwm_create_result_t;

void pwmout_reset(void);
// Private API for AudioPWMOut.
void pwmio_pwmout_set_top(pwmio_pwmout_obj_t *self, uint16_t top);
// Private APIs for RGBMatrix
enum pwmout_result_t pwmout_allocate(uint8_t slice, uint8_t ab_channel, bool variable_frequency, uint32_t frequency);
void pwmout_free(uint8_t slice, uint8_t ab_channel);
void pwmout_never_reset(uint8_t slice, uint8_t ab_channel);
void pwmout_reset_ok(uint8_t slice, uint8_t ab_channel);

// Private API for countio to claim both ab_channels on a slice
bool pwmio_claim_slice_ab_channels(uint8_t slice);
void pwmio_release_slice_ab_channels(uint8_t slice);