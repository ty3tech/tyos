#include "t3/rp2/pwm.h"


#if OS_CAPS(IO_PWM_OUT)

#include "hardware/clocks.h"
#include "hardware/platform_defs.h"
#include "t3/io/pwm.h"


uint32_t target_slice_frequencies[NUM_PWM_SLICES];
uint32_t slice_variable_frequency;

static uint32_t channel_use;
static uint32_t never_reset_channel;


static uint32_t _mask(uint8_t slice, uint8_t ab_channel) {
    return 1 << (slice * PWM_AB_CHANNELS_PER_SLICE + ab_channel);
}

bool pwm_claim_slice_ab_channels(uint8_t slice) {
    uint32_t channel_use_mask_a = _mask(slice, 0);
    uint32_t channel_use_mask_b = _mask(slice, 1);

    if ((channel_use & channel_use_mask_a) != 0) {
        return false;
    }
    if ((channel_use & channel_use_mask_b) != 0) {
        return false;
    }

    channel_use |= channel_use_mask_a;
    channel_use |= channel_use_mask_b;
    return true;
}

void pwm_release_slice_ab_channels(uint8_t slice) {
    uint32_t channel_mask = _mask(slice, 0);
    channel_use &= ~channel_mask;
    channel_mask = _mask(slice, 1);
    channel_use &= ~channel_mask;
}

void pwm_never_reset(uint8_t slice, uint8_t ab_channel) {
    never_reset_channel |= _mask(slice, ab_channel);
}

void pwmout_never_reset(pwmout_t *self) {
    pwm_never_reset(self->slice, self->ab_channel);

    never_reset_pin_number(self->pin->pin_num);
}

void pwm_reset_slice(size_t slice) {
    // Reset all slices
    bool reset = true;
    for (size_t ab_channel = 0; ab_channel < PWM_AB_CHANNELS_PER_SLICE; ab_channel++) {
        uint32_t channel_use_mask = _mask(slice, ab_channel);
        if ((never_reset_channel & channel_use_mask) != 0) {
            reset = false;
            continue;
        }
        channel_use &= ~channel_use_mask;
    }
    if (reset) {
        pwm_set_enabled(slice, false);
        target_slice_frequencies[slice] = 0;
        slice_variable_frequency &= ~(1 << slice);
    }
}

void pwm_reset_all(void) {
    for (size_t slice = 0; slice < PWM_SLICE_COUNT; slice++) {
        pwm_reset_slice(slice);
    }
}

pwmout_result_t __pwmout_allocate(uint8_t slice, uint8_t ab_channel, bool variable_frequency, uint32_t frequency) {
    uint32_t channel_use_mask = _mask(slice, ab_channel);

    // Check the channel first.
    if ((channel_use & channel_use_mask) != 0) {
        return PWMOUT_ALL_TIMERS_ON_PIN_IN_USE;
    }
    // Now check if the slice is in use and if we can share with it.
    if (target_slice_frequencies[slice] > 0) {
        // If we want to change frequency then we can't share.
        if (variable_frequency) {
            return PWMOUT_ALL_TIMERS_ON_PIN_IN_USE;
        }
        // If the other user wants a variable frequency then we can't share either.
        if ((slice_variable_frequency & (1 << slice)) != 0) {
            return PWMOUT_ALL_TIMERS_ON_PIN_IN_USE;
        }
        // If we're both fixed frequency but we don't match target frequencies then we can't share.
        if (target_slice_frequencies[slice] != frequency) {
            return PWMOUT_ALL_TIMERS_ON_PIN_IN_USE;
        }
    }

    channel_use |= channel_use_mask;
    if (variable_frequency) {
        slice_variable_frequency |= 1 << slice;
    }

    return PWMOUT_OK;
}

pwmout_result_t hal_pwm_init(pwmout_t *self) {
    if (self == NULL || self->pin == NULL) {
        return PWMOUT_INITIALIZATION_ERROR;
    }
    
    // TODO: claim_pin...
    pwmout_result_t result = PWMOUT_OK;

    if (self->requested_frequency == 0 || self->requested_frequency > (clock_get_hz(clk_sys) / 2)) {
        result = PWMOUT_INVALID_FREQUENCY;
        return result;
    }

    self->pin = self->pin;

    uint8_t slice = pwm_gpio_to_slice_num(self->pin->pin_num);
    uint8_t ab_channel = pwm_gpio_to_channel(self->pin->pin_num);

    // if (!pwm_claim_slice_ab_channels(slice)) {
    //     return PWMOUT_ALL_TIMERS_ON_PIN_IN_USE;
    // }

    result = __pwmout_allocate(slice, ab_channel, self->variable_frequency, self->requested_frequency);
    if (result != PWMOUT_OK) {
        return result;
    }

    self->slice = slice;
    self->ab_channel = ab_channel;

    if (target_slice_frequencies[slice] != self->requested_frequency) {
        // Reset the counter and compare values.
        pwm_hw->slice[slice].ctr = PWM_CH0_CTR_RESET;
        hal_pwm_set_duty_cycle(self, self->duty_cycle);
        hal_pwmout_set_frequency(self, self->requested_frequency);
    } else {
        hal_pwmout_set_frequency(self, self->requested_frequency);
        hal_pwm_set_duty_cycle(self, self->duty_cycle);
    }

    try(hal_pwmout_set_enabled(self, self->is_enabled));

    self->is_disposed = false;

    return result;
}

code_t hal_pwm_set_duty_cycle(pwmout_t *self, float duty) {
    uint16_t duty16 = (uint16_t)(duty * 65535.0f);
    // Do arithmetic in 32 bits to prevent overflow.
    uint16_t compare_count;
    if (duty16 == 65535) {
        // Ensure that 100% duty cycle is 100% full on and not rounded down,
        // but do MIN() to keep value in range, just in case.
        compare_count = MIN(UINT16_MAX, (uint32_t)self->top + 1);
    } else {
        compare_count = ((uint32_t)duty16 * self->top + PWM_MAX_TOP / 2) / PWM_MAX_TOP;
    }
    // compare_count is the CC register value, which should be TOP+1 for 100% duty cycle.
    pwm_set_chan_level(self->slice, self->ab_channel, compare_count);

    self->duty_cycle = duty;

    return CODE_SUCCESS;
}

code_t hal_pwmout_set_enabled(pwmout_t *self, bool enabled) {
    validatec(self != NULL, CODE_NULL_REF);
    validatecs(self->pin != NULL, CODE_INVALID_PARAM, "hal_pwmout_set_enabled: pin must be set before enabling PWM output");
    
    pwm_set_enabled(self->slice, enabled);

    // TODO: ensure this is how to properly enable/disable the PWM output.
    if (enabled) {
        // Connect to the pad last to avoid any glitches from changing settings.
        gpio_set_function(self->pin->pin_nums.gpio, GPIO_FUNC_PWM);
    } else {
        gpio_set_function(self->pin->pin_nums.gpio, GPIO_FUNC_NULL);
    }

    return CODE_SUCCESS;
}

void hal_pwmout_set_top(pwmout_t *self, uint16_t top) {
    self->actual_frequency = clock_get_hz(clk_sys) / top;
    self->top = top;
    pwm_set_clkdiv_int_frac(self->slice, 1, 0);
    pwm_set_wrap(self->slice, self->top);
}


void hal_pwmout_set_frequency(pwmout_t *self, uint32_t frequency) {
    if (frequency == 0 || frequency > (clock_get_hz(clk_sys) / 2)) {
        // raise_error
    }

    target_slice_frequencies[self->slice] = frequency;

    // For low frequencies use the divider to give us full resolution duty_cycle.
    if (frequency <= (clock_get_hz(clk_sys) / (1 << 16))) {
        // Compute the divisor. It's an 8 bit integer and 4 bit fraction. Therefore,
        // we compute everything * 16 for the fractional part.
        // This is 1 << 12 because 4 bits are the * 16.
        uint64_t frequency16 = ((uint64_t)clock_get_hz(clk_sys)) / (1 << 12);
        uint64_t div16 = frequency16 / frequency;
        // Round the divisor to try and get closest to the target frequency. We could
        // also always round up and use TOP to get us closer. We may not need that though.
        if (frequency16 % frequency >= frequency / 2) {
            div16 += 1;
        }
        if (div16 >= (1 << 12)) {
            div16 = (1 << 12) - 1;
        }
        self->actual_frequency = (frequency16 + (div16 / 2)) / div16;
        self->top = PWM_MAX_TOP;
        pwm_set_clkdiv_int_frac(self->slice, div16 / 16, div16 % 16);
        pwm_set_wrap(self->slice, self->top);
    } else {
        uint32_t top = clock_get_hz(clk_sys) / frequency;
        self->actual_frequency = clock_get_hz(clk_sys) / top;
        self->top = MIN(PWM_MAX_TOP, top);
        pwm_set_clkdiv_int_frac(self->slice, 1, 0);
        // Set TOP register. For 100% duty cycle, CC must be set to TOP+1.
        pwm_set_wrap(self->slice, self->top);
    }
    hal_pwm_set_duty_cycle(self, self->duty_cycle);
}

void hal_pwm_dispose(pwmout_t *self) {
    // pwm_release_slice_ab_channels(self->slice);
    // pwm_reset_slice(self->slice);

    uint32_t channel_mask = _mask(self->slice, self->ab_channel);
    channel_use &= ~channel_mask;
    never_reset_channel &= ~channel_mask;
    uint32_t slice_mask = ((1 << PWM_AB_CHANNELS_PER_SLICE) - 1) << (self->slice * PWM_AB_CHANNELS_PER_SLICE);
    if ((channel_use & slice_mask) == 0) {
        target_slice_frequencies[self->slice] = 0;
        slice_variable_frequency &= ~(1 << self->slice);
        pwm_set_enabled(self->slice, false);
    }
    self->is_disposed = true;
}

#endif