#pragma once


#include "t3/hal/core.h"


typedef enum {
    PROC_STATE_INIT,
    PROC_STATE_READY,
    PROC_STATE_STARTING,
    PROC_STATE_RUNNING,
    PROC_STATE_PAUSED,
    PROC_STATE_IDLE,
    PROC_STATE_STOPPING,
    PROC_STATE_STOPPED,
} proc_state_t;


typedef unsigned int proc_id_t;
typedef unsigned char cpu_id_t;
typedef code_t(*proc_entry_t)(void);

typedef struct __proc {
    proc_id_t id;
    cpu_id_t cpu;
    proc_entry_t entry;
    code_t (*proc_init)(struct __proc *self);
    code_t (*proc_update)(struct __proc *self);
    code_t retval;
    proc_state_t state;
    void *impl;
} proc_t;


extern void hal_proc_init(proc_t *self);
extern void hal_proc_run_async(proc_t *self);
extern void hal_proc_exit(proc_t *self);