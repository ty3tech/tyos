#pragma once

#include "t3/hal/cpu.h"
#include "t3/clock.h"
#include "t3/core/events.h"


#if OS_CAPS(IO_CPU)


#define CPU_CORE_CURRENT (cpu_get_current_core())
#define CPU_CORE_CURRENT_IN_IRQ_CONTEXT (cpu_core_is_in_interrupt_context(CPU_CORE_CURRENT))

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
inst_num_t cpu_get_current_core_num();
cpu_t *cpu_get_current();
cpu_core_t *cpu_get_current_core();
cpu_core_t *cpu_get_core(cpu_t *self, inst_num_t core_num);

// indicates if the core is currently active (initialized and running processes)
bool cpu_core_is_active(cpu_core_t *core);
// indicates if the core number is currently active (initialized and running processes)
bool cpu_core_num_is_active(inst_num_t core_num);
code_t cpu_core_init(cpu_core_t *core, cpu_t *cpu, inst_num_t core_num);
code_t cpu_core_run(cpu_core_t *core, code_t(*main)(void *args), void *args);
#if OS_CAPS(SYS_PROC)
code_t cpu_core_add_proc(cpu_core_t *core, proc_t *proc);
code_t cpu_core_remove_proc(cpu_core_t *core, proc_t *proc);
#endif
bool cpu_core_is_in_interrupt_context(cpu_core_t *core);
// clk_t *cpu_get_clk(cpu_core_t *cpu);

#endif