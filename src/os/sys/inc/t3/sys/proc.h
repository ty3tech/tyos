#pragma once


#include "t3/sys/core.h"
#include "t3/hal/proc.h"


#if OS_CAPS(SYS_PROC)

code_t proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, proc_handler_t init, proc_handler_t update, proc_handler_t dispose, proc_error_handler_t error_handler);
// TODO: rename to proc_launch?
code_t proc_run_async(proc_t *self);
code_t proc_stop(proc_t *self);
code_t proc_exit(proc_t *self, code_t exit_code);
bool proc_is_running(proc_t *self);
void proc_monitor(proc_t *self);
void proc_sleep(proc_t *self, ticks_t ticks);

#endif
