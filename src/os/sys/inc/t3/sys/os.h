#pragma once

#include "t3/hal/proc.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/sys/core.h"
#include "t3/sys/comm.h"


#define ALLOW_EXCEPTIONS 0

#define MAIN_PROC_ID 0xffffffff

typedef unsigned long long os_frame_t;

typedef enum {
    OS_STATE_STARTING,
    OS_STATE_RUNNING,
    OS_STATE_PAUSED,
    OS_STATE_SLEEPING,
    OS_STATE_RESTARTING,
    OS_STATE_STOPPING,
    OS_STATE_STOPPED,
} os_state_t;


typedef struct __sys {
    // mcu_t *mcu;
    system_id_t id;
    board_t *board;
    stopwatch_t clk;
    os_state_t state;
    syscomm_t comm;
    os_frame_t cur_frame;
    struct __module *modules;
} sys_t;


extern sys_t sys;

code_t sys_init();
void os_update();
code_t os_reg_frame_func(void (*func)(void *state), os_frame_t target_frame, void *state);