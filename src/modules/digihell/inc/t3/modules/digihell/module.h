#pragma once

#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/proc.h"
#include "t3/sys/kernel.h"
#include "t3/sys/messages.h"
#include "t3/io/controls.h"
#include "t3/io/uart.h"
#include "t3/audio/sn76489.h"
#include "t3/audio/playback.h"
#include "t3/audio/music.h"

#define ANALYZER_PROC_ID 0xdeadbeef

typedef struct {
    module_t base;
    proc_t analyzer_proc;
    sn76489_player_t player;
    sn76489_t synth;
    led_t led_red;
    led_t led_yellow;
    uart_t *uart_comm;
    rot_ctrl_t rot1;
    pot_ctrl_t pot1;
    pot_ctrl_t pot2;
    pot_ctrl_t pot3;
} digihell_module_t;


extern digihell_module_t mod;


code_t digihell_init();
code_t digihell_get_streams(stream_t **send, stream_t **recv);
code_t digihell_start();
code_t digihell_update();
code_t digihell_stop();
code_t digihell_enable(bool enabled);
void initialize_comm();
