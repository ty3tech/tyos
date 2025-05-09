#pragma once


#include "t3/sys/core.h"
#include "t3/hal/proc.h"


#if OS_CAPS(SYS_PROC)

int proc_priority_compare(datatype_comparison_t *comparison);

code_t proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, inst_num_t target_cpu_core, priority_t priority, proc_handler_t init, 
    proc_handler_t update, proc_handler_t dispose, proc_error_handler_t error_handler, void *state);
// TODO: rename to proc_launch?
code_t proc_run_async(proc_t *self);
code_t proc_stop(proc_t *self);
code_t proc_exit(proc_t *self, code_t exit_code);
bool proc_is_running(proc_t *self);
// continually updates the proc in a synchronous loop until it is stopped or disposed
void proc_monitor(proc_t *self);
// updates the proc by one frame depending on the proc's status
code_t proc_monitor_async(proc_t *self);
void proc_sleep(proc_t *self, ticks_t ticks);

#endif
