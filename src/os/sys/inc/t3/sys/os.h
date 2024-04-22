#pragma once

#include "t3/io/board.h"
#include "t3/time.h"


typedef enum {
    OS_STATE_STARTING,
    OS_STATE_RUNNING,
    OS_STATE_PAUSED,
    OS_STATE_SLEEPING,
    OS_STATE_RESTARTING,
    OS_STATE_STOPPING,
    OS_STATE_STOPPED,
} os_state_t;


typedef struct {
    // mcu_t *mcu;
    board_t *board;
    stopwatch_t clk;
    os_state_t state;
} sys_t;


extern sys_t sys;

void sys_init();
void os_update();