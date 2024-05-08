#pragma once


#include "t3/sys/core.h"
#include "t3/hal/proc.h"


void proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, proc_entry_t entry);
void proc_run_async(proc_t *self);
void proc_exit(proc_t *self, code_t exit_code);
void proc_monitor(proc_t *self);