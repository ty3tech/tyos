#pragma once


#include "t3/io/pins.h"
#include "t3/io/pwm.h"
#include "t3/core/time.h"


#if OS_CAPS(IO_BUZZER)

typedef struct {
    // frequency, in Hz, of the tone to play. 
    // if frequency is 0, the buzzer will not sound
    uint32_t frequency;
    // duration, in ticks, of the tone to play.
    // if duration is 0, the buzzer will sound indefinitely until stopped
    ticks_t duration;
} buzzer_tone_t;

typedef struct {
    buzzer_tone_t *tones;
    len_t tone_count; // Number of tones in the sequence
    ticks_t repeat_interval; // Interval in ticks to repeat the sequence, 0 for no
    ticks_t elapsed; // Elapsed time in ticks since the sequence started
    index_t tone_index; // Elapsed time in ticks since the sequence started
} buzzer_sequence_t;

typedef struct {
    pwmout_t *pwm; // PWM output for the buzzer
    timed_func_t *play_timer; // Function to call when playing the buzzer
    buzzer_sequence_t *sequence; // optional sequence of tones that is currently playing
    uint32_t frequency;
} buzzer_t;

typedef struct {
    uint32_t frequency; // Frequency of the buzzer in Hz
    float duty_cycle; // Duty cycle of the buzzer in percentage (0-100)
    io_pin_t *pwm_pin; // pin with which to create the PWM output
    pwmout_t *pwm; // PWM output for the buzzer
    bool is_enabled; // Whether the buzzer starts enabled or not
    timed_func_t *play_timer; // Function to call when playing the buzzer
    buzzer_sequence_t *sequence; // optional sequence of tones to play
} buzzer_config_t;
#define BUZZER_CONFIG_DEFAULTS \
    .frequency = 1046, \
    .duty_cycle = .5, \
    .pwm_pin = NULL, \
    .pwm = NULL, \
    .is_enabled = false
#define BUZZER_CONFIG(...) CONFIG(buzzer_config_t, BUZZER_CONFIG_DEFAULTS, OPT_VARGS(__VA_ARGS__))


code_t buzzer_init(buzzer_t *self, buzzer_config_t *config);
code_t buzzer_init_pwm(buzzer_t *self, pwmout_t *pwm, buzzer_config_t *config);
code_t buzzer_init_gpio(buzzer_t *self, io_pin_t *pwm_pin, buzzer_config_t *config);
code_t buzzer_set_frequency(buzzer_t *self, uint32_t frequency);
uint32_t buzzer_get_frequency(buzzer_t *self);
code_t buzzer_set_duty_cycle(buzzer_t *self, float duty_cycle);
float buzzer_get_duty_cycle(buzzer_t *self);
bool buzzer_is_playing(buzzer_t *self);
code_t buzzer_play(buzzer_t *self, ticks_t duration);
code_t buzzer_play_tone(buzzer_t *self, buzzer_tone_t *tone);
code_t buzzer_play_sequence(buzzer_t *self, buzzer_sequence_t *sequence);
code_t buzzer_stop(buzzer_t *self);
void buzzer_dispose(buzzer_t *self);

#endif
