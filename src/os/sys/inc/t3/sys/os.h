#pragma once

#include "t3/core.h"
#include "t3/hal/proc.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/nullable.h"
#include "t3/sys/core.h"
#include "t3/sys/comm.h"
#include "t3/sys/thread.h"


#define ALLOW_EXCEPTIONS 0
#define REPORT_FRAME_ALLOCS 0
#define REGISTERED_MODULES_MAX 16
// TODO: generate this in the build script
#define REGISTERED_MODULES_COUNT 1


#define MAIN_PROC_ID 0xffffffff

typedef unsigned int os_frame_t;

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
    // TODO: this shouldn't be a pointer, the impl can be but the sys ref should live here
    board_t *board;
    stopwatch_t clk;
    os_state_t state;
    os_frame_t frame;
    syscomm_t comm;
    thread_t *main_thread;
    struct __module **modules;
} sys_t;

typedef struct {
    struct __module *module;
    nullable_int8_t requested_core;
    nullable_ticks_t init_delay;
    nullable_ticks_t start_delay;
} module_reg_t;



extern struct __sys sys;

void module_register(module_reg_t reg);

code_t os_init(proc_handler_t main_exit);
// void os_update();
void os_switch_context(inst_num_t core_num);
// void os_begin_frame();
// void os_end_frame();

id32_t os_reg_timed_func(ticks_t target_ticks, ticks_t repeat, void (*func)(void *state), void *state);
code_t os_stop_timed_func(id32_t func_id);
len_t os_clear_timed_funcs();

code_t os_reg_frame_func(void (*func)(void *state), frame_t target_frame, void *state);


extern void port_switch_context();
extern void port_start_first_task();
