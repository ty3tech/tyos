#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/pwm.h"
#include "t3/audio/core.h"
#include "t3/audio/playback.h"
#include "t3/audio/sound.h"
#include "t3/ic/io/snx4595.h"


#if OS_CAPS(AUDIO_SN76489)


#define SN76489_NUM_TONE_CHANNELS   3
#define SN76489_NUM_NOISE_CHANNELS  1
#define SN76489_NUM_CHANNELS        (SN76489_NUM_TONE_CHANNELS + SN76489_NUM_NOISE_CHANNELS)
#define SN76489_CH_NOISE            3
#define SN76489_MAX_ATTEN           0b1110
#define SN76489_ATTEN_MUTE          0b1111
#define SN76489_OUTPUT_PIN_COUNT    8


typedef enum {
    SN76489_NOISE_PERIODIC = 0,
    SN76489_NOISE_WHITE = 1,
    SN76489_NOISE_NONE = 2,
} sn76489_noise_t;

typedef enum {
    SN76489_SHIFT_512 = 0,
    SN76489_SHIFT_1024 = 1,
    SN76489_SHIFT_2048 = 2,
    SN76489_SHIFT_TONE_3 = 3,
} sn76489_shift_t;

typedef struct {
    sn76489_noise_t type;
    sn76489_shift_t shift_rate;
} sn76489_noise_channel_t;

typedef enum {
    SN76489_FLAGS_NONE = 0,
    // if set, the SN76489 will automatically update the output pins after any change to 
    // the channels tone, attenuation, or noise type/shift rate. if not set, the output 
    // pins will only be updated when the player is updated
    SN76489_FLAGS_AUTO_UPDATE = 1,
} sn76489_flags_t;

typedef struct {
    audio_player_config_t base;
    uint32_t clock_freq;
    uint32_t min_tone;
    uint32_t max_tone;
    io_pin_t *ce;
    io_pin_t *we;
    io_pin_t *rdy;
    io_pin_t *outputs[SN76489_OUTPUT_PIN_COUNT];
    // optional, if set, the SN76489 will use this PWM output for the clock signal
    // if omitted, one will be allocated internally
    pwmout_t *clk_pwm; 
    // optional, if set, the SN76489 will attempt to use this pin to create a PWM output for the clock signal
    // if omitted, one will be allocated internally
    io_pin_t *clk_pin;
    // if true, the SN76489 will set the SN76489_FLAGS_AUTO_UPDATE, causing automatic updates 
    // of the output pins after any change to the channels tone, attenuation, or noise type/shift rate
    bool auto_update; 
#if OS_CAPS(IC_SNx4595)
    snx4595_t *shift_reg;
#endif
} sn76489_config_t;
#define SN76489_CONFIG_DEFAULT \
    .clock_freq = 1600000, \
    .min_tone = 100, \
    .max_tone = 20000, \
    .ce = NULL, \
    .we = NULL, \
    .rdy = NULL, \
    .outputs = {NULL}, \
    .clk_pwm = NULL, \
    .clk_pin = NULL, \
    .auto_update = true, \
    .shift_reg = NULL
#define SN76489_CONFIG(...) CONFIG(sn76489_config_t, SN76489_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))
    
typedef struct {
    uint16_t value;
    uint8_t atten;
} sn76489_channel_t;

// typedef struct {
//     sn76489_noise_t noise_type;
//     uint8_t atten;
// } sn76489_noise_channel_t;

typedef struct {
    audio_impl_t audio_impl;
    pwmout_t *clock;
    uint32_t clock_freq;
    uint32_t min_tone;
    uint32_t max_tone;
    uint8_t buf[1];
    io_pin_t *ce;
    io_pin_t *we;
    io_pin_t *rdy;
    io_pin_t *outputs[SN76489_OUTPUT_PIN_COUNT];
    snx4595_t *shift_reg;
    sn76489_channel_t channels[SN76489_NUM_CHANNELS];
    sn76489_flags_t flags;
} sn76489_t;


#if OS_CAPS(AUDIO_PLAYBACK)
//**** SN76489 PLAYER ****//
typedef struct {
    audio_player_t base;
    sn76489_t *hw;
} sn76489_player_t;


sn76489_player_t *sn76489_player_create(sn76489_t *hw, audio_player_config_t *config);
code_t sn76489_player_init(sn76489_player_t *self, sn76489_t *hw, audio_player_config_t *config);

#endif

#if OS_CAPS(AUDIO_SOUND)
typedef struct {
    noise_sound_t *base;
    sn76489_noise_t type;
    sn76489_shift_t rate;
} sn76489_noise_sound_t;

typedef struct __sn76489_sound {
    sound_t base;
    sn76489_noise_sound_t noise;
} sn76489_sound_t;

code_t sn76489_sound_init(sn76489_sound_t *sound, sn76489_t *hw);

#endif


sn76489_t *sn76489_create(sn76489_config_t *config);
code_t sn76489_init(sn76489_t *self, sn76489_config_t *config);
audio_impl_t *sn76489_get_audio_impl(sn76489_t *self);
void sn76489_mute(sn76489_t *self);
code_t sn76489_set_atten(sn76489_t *self, uint8_t channel, uint8_t atten);
code_t sn76489_set_noise(sn76489_t *self, sn76489_noise_t noise_type, sn76489_shift_t shift_rate);
code_t sn76489_set_tone(sn76489_t *self, uint8_t channel, uint16_t freq);
uint16_t sn76489_get_tone(sn76489_t *self, uint8_t channel);
uint8_t sn76489_get_atten(sn76489_t *self, uint8_t channel);
sn76489_noise_t sn76489_get_noise_type(sn76489_t *self);
sn76489_shift_t sn76489_get_noise_shift_rate(sn76489_t *self);
// flushes all current channel values to the SN76489. if SN76489_FLAGS_AUTO_UPDATE is set, 
// this call should not be necessary but will force an update of the output pins anyway
code_t sn76489_update(sn76489_t *self);
void sn76489_dispose(sn76489_t *self);


#endif