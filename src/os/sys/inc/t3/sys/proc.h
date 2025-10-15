#pragma once


#include "t3/sys/core.h"
#include "t3/io/cpu.h"
#include "t3/nullable.h"


#if OS_CAPS(SYS_PROC)


#define CFG_SYS_PROC_VERIFY_MULTICORE_LAUNCH 0

#define PROC_CURRENT (CPU_CORE_CURRENT->active_proc)

typedef struct {
    char *name;
    nullable_uint32_t proc_id;
    cpu_core_t *target_cpu_core;
    nullable_uint8_t target_cpu_id;
    nullable_uint8_t target_cpu_core_num;
    priority_t priority;
    proc_handler_t init;
    proc_handler_t start;
    proc_handler_t update;
    proc_handler_t dispose;
    proc_error_handler_t error_handler;
    proc_run_mode_t run_mode;
    void *state;
    impl_t impl;
} proc_config_t;

#define PROC_CONFIG_DEFAULTS \
    .name = NULL, \
    .proc_id = NULLABLE_EMPTY(uint32), \
    .target_cpu_core = NULL, \
    .target_cpu_id = NULLABLE_EMPTY(uint8), \
    .target_cpu_core_num = NULLABLE_EMPTY(uint8), \
    .priority = PRIORITY_DEFAULT, \
    .init = NULL, \
    .start = NULL, \
    .update = NULL, \
    .dispose = NULL, \
    .error_handler = NULL, \
    .run_mode = PROC_RUN_MODE_ASYNCHRONOUS, \
    .state = NULL, \
    .impl = NULL
#define PROC_CONFIG(...) CONFIG(proc_config_t, PROC_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))


int proc_priority_compare(datatype_comparison_t *comparison);

code_t proc_init(proc_t *self, proc_config_t *config);
// code_t proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, inst_num_t target_cpu_core, priority_t priority, proc_handler_t init, 
//     proc_handler_t update, proc_handler_t dispose, proc_error_handler_t error_handler, void *state);
// TODO: rename to proc_launch?
code_t proc_run_async(proc_t *self);
code_t proc_start(proc_t *self);
code_t proc_update(proc_t *self);
code_t proc_stop(proc_t *self);
// requests the process to stop gracefully, and after waiting for the specified timeout, it will return an error code if the process hasn't stopped
code_t proc_stop_wait(proc_t *self, ticks_t timeout);
// requests the process to stop gracefully, and after waiting for the specified timeout, it will forcefully terminate the process if it hasn't stopped
code_t proc_stop_exit(proc_t *self, ticks_t timeout, code_t exit_code);
code_t proc_exit(proc_t *self, code_t exit_code);
bool proc_is_running(proc_t *self);
// continually updates the proc in a synchronous loop until it is stopped or disposed
void proc_monitor(proc_t *self);
// updates the proc by one frame depending on the proc's status
code_t proc_monitor_async(proc_t *self);
void proc_sleep(proc_t *self, ticks_t ticks);
bool proc_is_active(proc_t *self);
code_t proc_yield();
code_t proc_resume();

#endif
