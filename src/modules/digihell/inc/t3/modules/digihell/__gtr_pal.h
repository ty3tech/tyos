#pragma once

#include "t3/core.h"
#include "t3/core/log.h"
#include "t3/io/pins.h"
#include "t3/io/controls.h"
#include "t3/core/time.h"
#include "t3/audio/spectrum.h"
#include "t3/audio/sn76489.h"
#include "t3/audio/freq_mon.h"
#include "t3/audio/playback.h"
#include "t3/audio/song.h"
#include "t3/io/mcp3200.h"
#include "t3/io/lcd.h"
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

void menu_init();
void init_audio_player(playback_source_t *source);
code_t play_guitar();

void generate_song();
