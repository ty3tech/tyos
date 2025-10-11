// #pragma once


// #include "t3/hal/core.h"
// #include "t3/hal/cpu.h"


// #if OS_CAPS(SYS_PROC)

// struct __proc;

// typedef enum {
//     PROC_STATUS_INIT,
//     PROC_STATUS_READY,
//     PROC_STATUS_STARTING,
//     PROC_STATUS_RUNNING,
//     PROC_STATUS_PAUSED,
//     PROC_STATUS_SLEEPING,
//     PROC_STATUS_IDLE,
//     PROC_STATUS_STOP_REQUESTED,
//     PROC_STATUS_STOPPING,
//     PROC_STATUS_STOPPED,
//     PROC_STATUS_DISPOSING,
//     PROC_STATUS_DISPOSED,
// } proc_status_t;

// // TODO: determine if this is needed or safe... procs should eventually run autonomously
// // and each scheduler will interrupt the current proc and switch context when needed
// typedef enum {
//     PROC_RUN_MODE_SYNCHRONOUS,
//     PROC_RUN_MODE_ASYNCHRONOUS,
// } proc_run_mode_t;

// typedef id32_t proc_id_t;
// typedef code_t(*proc_handler_t)(struct __proc *proc);
// typedef code_t(*proc_error_handler_t)(struct __proc *self, code_t error_code);

// #define PROC_ID_INVALID ID32_INVALID
// #define CPU_ID_INVALID 0xff
// #define CPU_ID_NONE 0xfe
// #define CPU_ID_ANY 0xfd
// #define CPU_ID_ALL 0xfc

// // TODO: hal compatible async lock
// typedef struct {
//     struct __proc *proc;
//     bool is_locked;
// } async_lock_t;

// // supports prioritizable_i interface
// typedef struct __proc {
//     priority_t priority;
//     proc_id_t id;
//     cpu_core_t *cpu_core;
//     proc_run_mode_t run_mode;
// #if OS_CAPS(SYS_IPC)
//     stream_t ipc_stream;
// #endif
//     proc_handler_t proc_init;
//     proc_handler_t proc_start;
//     proc_handler_t proc_update;
//     proc_handler_t proc_stop;
//     proc_handler_t proc_dispose;
//     proc_error_handler_t proc_error;
//     code_t retval;
//     proc_status_t status;
//     ticks_t last_status_change;
//     void *state;
//     void *impl;
// } proc_t;




// extern proc_t main_proc;


// extern code_t hal_proc_init(proc_t *self);
// extern code_t hal_proc_run_async(proc_t *self);
// extern void hal_proc_sleep(proc_t *self, ticks_t ticks);
// extern code_t hal_proc_exit(proc_t *self);
// extern code_t hal_proc_reset(proc_t *self);

// #endif