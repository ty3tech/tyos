#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "t3/core.h"
#include "t3/io.h"
// TODO: HAL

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
    uint pin; // TODO: use output_pin_t?
    uint8_t slice;        // 0-7
    uint8_t ab_channel;   // 0-1: A or B slice channel
    bool variable_frequency;
    uint16_t duty_cycle;
    uint32_t actual_frequency;
    uint16_t top;
    bool is_disposed;
} pwmout_t;

typedef struct {
    pwmout_t *pwmout;
    pwmout_result_t code;
} pwmout_create_result_t;

void pwm_reset(void);
void pwmout_set_top(pwmout_t *self, uint16_t top);
pwmout_create_result_t *pwmout_create(uint pin, uint16_t duty, uint32_t frequency, bool variable_frequency);
extern void pwmout_set_duty_cycle(pwmout_t *self, uint16_t duty);
void pwmout_set_frequency(pwmout_t *self, uint32_t frequency);
// enum pwmout_result_t pwmout_allocate(uint8_t slice, uint8_t ab_channel, bool variable_frequency, uint32_t frequency);
void pwmout_dispose(pwmout_t *self);
// void pwmout_free(uint8_t slice, uint8_t ab_channel);
void pwm_never_reset(uint8_t slice, uint8_t ab_channel);
bool pwm_claim_slice_ab_channels(uint8_t slice);
void pwm_release_slice_ab_channels(uint8_t slice);