#pragma once


#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/audio/sn76489.h"
#include "t3/audio/playback.h"
#include "t3/audio/music.h"
#include "t3/core/log.h"

typedef struct {
    music_meta_t music;
} app_meta_t;

typedef struct {
    module_t base;
    sn76489_t synth;
    sn76489_player_t player;
    app_meta_t meta;
} rando_module_t;


extern rando_module_t mod;



void rando_init();
void rando_start();
void rando_update();
void rando_stop();