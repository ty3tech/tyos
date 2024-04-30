#pragma once

#include "t3/core.h"
#include "t3/log.h"
#include "t3/io.h"
#include "t3/controls.h"
#include "t3/time.h"
#include "t3/spectrum.h"
#include "t3/sn76489.h"
#include "t3/freq_mon.h"
#include "t3/playback.h"
#include "t3/song.h"
#include "t3/mcp3200.h"
#include "t3/lcd.h"
#include "t3/rp2/board.h"

#define RETVAL_NORMAL 0
#define CORE_SYNC_FLAG 951



typedef struct {
    pico_board_t base;
    led_t led_red;
    led_t led_yellow;
    pot_ctrl_t pot1;
    pot_ctrl_t pot2;
    pot_ctrl_t pot3;
    lcd_t lcd;
    rot_ctrl_t rot1;
} gtr_pal_board_t;

typedef struct {
    music_meta_t music;
} app_meta_t;

typedef struct {
    gtr_pal_board_t board;
    app_meta_t meta;
    stopwatch_t clock;
    // output_pin_t led_red;
    // output_pin_t led_yellow;
    // spectrum_analyzer_t *spectrum;
    sn76489_t synth;
    // freq_mon_t *freq_mon;
    // input_adc_t *pot1;
    // input_adc_t *pot2;
    // input_adc_t *pot3;
    // pot_ctrl_t pot1;
    // pot_ctrl_t pot2;
    // pot_ctrl_t pot3;
    mcp3200_t adc2;
    sn76489_player_t player;
    // music_generator_t song_gen;
} binary_hell_t;

extern bool is_running;
extern int core1_retval;
extern int core0_retval;

void async_reset();
bool __wait_async();
void __ready_async();
void run_async(char *proc_name, void (*entry)(void));
void exit_async(int retval);

void monitor_freq();
void analyze_spectrum();
void peak_detect();

void menu_init(binary_hell_t *app);
void init_audio_player(binary_hell_t *app, playback_source_t *source);
void play_guitar(binary_hell_t *app);

void generate_song(binary_hell_t *app);
