#pragma once

#include "t3/hal/cpu.h"
#include "t3/hal/proc.h"
#include "t3/clock.h"
#include "t3/core/events.h"


// 0 for no limit
#if OS_CAPS(SYS_PROC)
#define CPU_CORE_MAX_PROCS 8
#else
#define CPU_CORE_MAX_PROCS 0
#endif

code_t cpu_init(cpu_t *cpu, cpu_id_t id);
// retrieves the current CPU id of the calling code
inst_num_t cpu_get_id();

// retrieves the current core number of the calling code
inst_num_t cpu_get_core_num();
code_t cpu_core_init(cpu_core_t *core, cpu_t *cpu, inst_num_t core_num);
code_t cpu_core_run(cpu_core_t *core, code_t(*main)(void *args), void *args);
#if OS_CAPS(SYS_PROC)
code_t cpu_core_add_proc(cpu_core_t *core, proc_t *proc);
code_t cpu_core_remove_proc(cpu_core_t *core, proc_t *proc);
#endif
// clk_t *cpu_get_clk(cpu_core_t *cpu);