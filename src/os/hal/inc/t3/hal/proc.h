#pragma once


#include "t3/hal/core.h"


struct __proc;

typedef enum {
    PROC_STATE_INIT,
    PROC_STATE_READY,
    PROC_STATE_STARTING,
    PROC_STATE_RUNNING,
    PROC_STATE_PAUSED,
    PROC_STATE_SLEEPING,
    PROC_STATE_IDLE,
    PROC_STATE_STOP_REQUESTED,
    PROC_STATE_STOPPING,
    PROC_STATE_STOPPED,
} proc_state_t;


typedef unsigned int proc_id_t;
typedef unsigned char cpu_id_t;
typedef code_t(*proc_handler_t)(struct __proc *proc);
typedef code_t(*proc_error_handler_t)(struct __proc *self, code_t error);

// TODO: hal compatible async lock
typedef struct {
    struct __proc *proc;
    bool is_locked;
} async_lock_t;

typedef struct __proc {
    proc_id_t id;
    cpu_id_t cpu;
    proc_handler_t proc_init;
    proc_handler_t proc_update;
    proc_handler_t proc_dispose;
    proc_error_handler_t proc_error;
    code_t retval;
    proc_state_t state;
    void *impl;
} proc_t;

// TODO: consolidate this with cpu_core_t from hal/cpu.h
typedef struct {
    cpu_id_t id;
    proc_t *proc;
    code_t error;
} cpu_t;


extern proc_t main_proc;


extern code_t hal_proc_init(proc_t *self);
extern code_t hal_proc_run_async(proc_t *self);
extern void hal_proc_sleep(proc_t *self, ticks_t ticks);
extern code_t hal_proc_exit(proc_t *self);