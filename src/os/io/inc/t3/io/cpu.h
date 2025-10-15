#pragma once

#include "t3/hal/cpu.h"
#include "t3/clock.h"
#include "t3/core/events.h"


#if OS_CAPS(IO_CPU)


#define CPU_CORE_CURRENT (cpu_get_current_core())
#define CPU_CORE_CURRENT_NUM (cpu_get_current_core_num())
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
code_t cpu_core_run(cpu_core_t *core, cpu_core_entry_t entry, void *args);
#if OS_CAPS(SYS_PROC)
code_t cpu_core_add_proc(cpu_core_t *core, proc_t *proc);
code_t cpu_core_remove_proc(cpu_core_t *core, proc_t *proc);
#endif
bool cpu_core_is_in_interrupt_context(cpu_core_t *core);
// sets the active proc for the core, ensuring that the current active proc is in a proper state if there is one
// and that the new proc is in a proper state to be activated.
// the new proc to activate must be assigned to the core already, or unassigned. this function will not assign
// a proc to a core, that must be done with cpu_core_add_proc() first.
// If there is a current active proc, it must already be in a yielding state before another proc can be set active
// If the new proc is NULL, the active proc is cleared, otherwise
// the new proc must be in a ready, paused, sleeping, or idle state to be activated
// the new proc must be resumed after calling this function, this function does not change the proc state
// if the new proc is the same as the current active proc, no changes are made and CODE_NO_CHANGE is returned
code_t cpu_core_active_proc_set(cpu_core_t *core, proc_t *proc);
proc_t *cpu_core_active_proc_get(cpu_core_t *core);
uint32_t *cpu_core_get_sp(void);

#endif
