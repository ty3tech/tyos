#pragma once


#include "t3/sys/comm.h"


typedef enum {
    PLAYBACK_ACTION_START,
    PLAYBACK_ACTION_PAUSE,
    PLAYBACK_ACTION_RESUME,
    PLAYBACK_ACTION_STOP,
} playback_action_t;


typedef struct {
    syscomm_msg_t base;
    playback_action_t action;
    unsigned int track_id;
} syscomm_msg_playback_t;