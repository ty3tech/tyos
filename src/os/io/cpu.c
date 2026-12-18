#include "t3/io/cpu.h"
#include "t3/hal/board.h"
#include "t3/io/board.h"
#include "t3/io/irq.h"
#include "t3/math.h"


#if OS_CAPS(IO_CPU)

// TODO: support for multiple CPU's?? doesn't seem likely but you never know

WEAK code_t hal_cpu_init(cpu_t *cpu) {
    return CODE_UNHANDLED;
}

code_t cpu_init(cpu_t *cpu, cpu_id_t id) {
    cpu->id = id;
    cpu->architecture = CPU_ARCHITECTURE_UNKNOWN;
    cpu->type = CPU_TYPE_UNKNOWN;
    cpu->core_cnt = BOARD_CPU_CORE_COUNT;
    cpu->impl = NULL;

    code_t result = hal_cpu_init(cpu);

    if (cpu->architecture == CPU_ARCHITECTURE_UNKNOWN) {
        error(CODE_INVALID_OPTION, "cpu%i architecture not set", id);
    }
    if (cpu->type == CPU_TYPE_UNKNOWN) {
        error(CODE_INVALID_OPTION, "cpu%i type not set", id);
    }
    return result;
}

#if BOARD_CPU_COUNT == 1
WEAK cpu_id_t hal_cpu_get_id() {
    return 0;
}
#endif

cpu_id_t cpu_get_id() {
    return hal_cpu_get_id();
}



WEAK code_t hal_cpu_core_init(cpu_core_t *core) {
    return CODE_UNHANDLED;
}

code_t cpu_core_init(cpu_core_t *core, cpu_t *cpu, inst_num_t core_num) {
    core->cpu = cpu;
    core->id = (cpu->id * BOARD_CPU_CORE_COUNT) + core_num;
#if BOARD_CPU_CORE_COUNT > 1
    core->core_num = core_num;
#endif
#if OS_CAPS(IO_IRQ)
    core->active_irqs = 0;
#endif
    core->impl = NULL;
    core->main = NULL;
    core->active_proc = NULL;
    core->result = CODE_SUCCESS;

#if OS_CAPS(SYS_PROC)
    sortlist_config_t proc_list_cfg = SORTLIST_CONFIG();
    debug_name_set(&proc_list_cfg, "os_procs");
    proc_list_cfg.item_type.datatype = DATATYPE_OBJECT;
    proc_list_cfg.item_type.size_hint = sizeof(ptr_t);
    proc_list_cfg.auto_sort = true;
    proc_list_cfg.sort_dir = SORT_DIR_ASCENDING;
    proc_list_cfg.allow_duplicates = false;
    proc_list_cfg.compare = prioritizable_compare;
    if_not_try(sortlist_init(&core->procs, &proc_list_cfg)) {
        return error(CODE_ALLOC_FAIL, "failed to create proc list for cpu core %i", core_num);
    }
#endif

#if OS_CAPS(CORE_TIMED_FUNCS)
    core->exec_timed_func = NULL;

    log_config_t log_cfg = LOG_CONFIG();
    log_cfg.tag = "timed_func_pool";

    log_cfg.tag = "timed_funcs_list";
    sortlist_config_t list_cfg = SORTLIST_CONFIG();
    debug_name_set(&list_cfg, "timed_funcs_list");
    list_cfg.item_type.datatype = DATATYPE_OBJECT;
    list_cfg.item_type.size_hint = sizeof(timed_func_t);
    list_cfg.compare = timed_func_compare;
    list_cfg.allow_duplicates = false;
    list_cfg.auto_sort = true;
    list_cfg.log_config = &log_cfg;
    sortlist_init(&core->timed_funcs, &list_cfg);

    sortlist_config_t tf_list_cfg = SORTLIST_CONFIG();
    debug_name_set(&tf_list_cfg, "cpu_core_timed_funcs");
    tf_list_cfg.item_type.datatype = DATATYPE_OBJECT;
    tf_list_cfg.item_type.size_hint = sizeof(timed_func_t);
    tf_list_cfg.auto_sort = true;
    tf_list_cfg.sort_dir = SORT_DIR_ASCENDING;
    tf_list_cfg.allow_duplicates = false;
    tf_list_cfg.compare = timed_func_compare;
    if_not_try(sortlist_init(&core->timed_funcs, &tf_list_cfg)) {
        return error(CODE_ALLOC_FAIL, "failed to create timed func list for cpu core %i", core_num);
    }
#endif

#if OS_CAPS(CORE_EVENTS)
    event_init(&core->on_proc_added);
    event_init(&core->on_proc_removed);
    event_init(&core->on_idle);
#endif

    return hal_cpu_core_init(core);
}


#if BOARD_CPU_CORE_COUNT == 1
WEAK code_t hal_cpu_get_core_num() {
    return 0;
}
#endif

WEAK cpu_t *hal_cpu_get_current() {
#if BOARD_CPU_COUNT == 1
    board_get_cpu(&BOARD_LOCAL, 0);
#else
    inst_num_t core_num = cpu_get_current_core_num();
    if (core_num < 0 || core_num >= BOARD_CPU_CORE_COUNT) {
        error(CODE_INDEX_OUT_OF_RANGE, "hal_cpu_get_current: core number %i is out of range (0-%i)", core_num, BOARD_CPU_CORE_COUNT - 1);
        return NULL;
    }
    return &BOARD_LOCAL.cpu[core_num];
#endif
}

cpu_t *cpu_get_current() {
    return hal_cpu_get_current();
}

WEAK code_t hal_cpu_core_empty(cpu_core_t *core) {
    return CODE_UNHANDLED;
}

inst_num_t cpu_get_current_core_num() {
    return hal_cpu_get_core_num();
}

cpu_core_t *cpu_get_core(cpu_t *self, inst_num_t core_num) {
    if (core_num < 0 || core_num >= self->core_cnt) {
        error(CODE_INDEX_OUT_OF_RANGE, "cpu_get_core: core number %i is out of range (0-%i)", core_num, self->core_cnt - 1);
        return NULL;
    }
    return &self->cores[core_num];
}

cpu_core_t *cpu_get_current_core() {
    cpu_t *cpu = cpu_get_current();
    if (cpu == NULL) {
        error(CODE_NULL_REF, "cpu_get_current_core: current CPU is NULL");
        return NULL;
    }
    return cpu_get_core(cpu, cpu_get_current_core_num());
}

bool cpu_core_is_active(cpu_core_t *core) {
    if (core == NULL) {
        return false;
    }
#if OS_CAPS(SYS_PROC)
    if (core->procs.count > 0 || core->main != NULL) {
        return true;
    }
#endif
    return false;
}

bool cpu_core_num_is_active(inst_num_t core_num) {
    cpu_t *cpu = cpu_get_current();
    cpu_core_t *core = cpu_get_core(cpu, core_num);
    return cpu_core_is_active(core);
}

code_t cpu_core_run(cpu_core_t *core, cpu_core_entry_t entry, void *args) {
    if (core->main != NULL) {
        return error(CODE_INVALID_STATE, "cpu core %i already has a main function: %p. the core must first be stopped to run a new entry function.", core->id, core->main);
    }

    core->main = entry;
    core->result = CODE_IN_PROGRESS;
    return hal_cpu_core_run(core->core_num, entry, false, 0, args);
    // return hal_cpu_core_run(core->core_num, entry, false, true, to_ticks(10, TIME_PREC_S), args);
}

#if OS_CAPS(SYS_PROC)
code_t cpu_core_add_proc(cpu_core_t *core, proc_t *proc) {
    validate(core != NULL);
    validate(proc != NULL);
    validatecsf(proc->cpu_core->id == core->id, CODE_INVALID_STATE, "proc %x is not running on the correct cpu core %i != %i", proc->id, proc->cpu_core->id, core->id);

    if (CPU_CORE_MAX_PROCS > 0 && core->procs.count >= CPU_CORE_MAX_PROCS) {
        return error(CODE_OUT_OF_MEMORY, "cpu core %i has reached max proc count of: %i", core->id, CPU_CORE_MAX_PROCS);
    }

    // TODO: probably want to use a mutex or some other synchronization mechanism here
    // to ensure that the proc list is not modified while we are adding a proc
    if_try(sortlist_add(&core->procs, proc)) {
        proc->cpu_core = core;
#if OS_CAPS(CORE_EVENTS)
        event_emit(&core->on_proc_added, core, proc);
#endif
        info("added proc %x (%s) to cpu core %i", proc->id, proc->name, core->id);
        return CODE_SUCCESS;
    } else {
        return error(CODE_OUT_OF_MEMORY, "failed to add proc %x to cpu core %i", proc->id, core->id);
    }
}

code_t cpu_core_remove_proc(cpu_core_t *core, proc_t *proc) {
    validate(core != NULL);
    validate(proc != NULL);

    if (proc->cpu_core == core) {
        info("removing proc %x (%s) from cpu core %i", proc->id, proc->name, core->id);
        
        if_try(sortlist_remove(&core->procs, proc)) {
            proc->cpu_core = NULL;
#if OS_CAPS(CORE_EVENTS)
            event_emit(&core->on_proc_removed, core, proc);
#endif
            if (core->procs.count == 0) {
                hal_cpu_core_empty(core);
#if OS_CAPS(CORE_EVENTS)
                event_emit(&core->on_idle, core, proc);
#endif
            }
            return CODE_SUCCESS;
        }
        return error(CODE_NOT_FOUND, "proc %x is not in the list of cpu core %i", proc->id, core->id);
    } else {
        return error(CODE_INVALID_STATE, "proc %x is not on cpu core %i", proc->id, core->id);
    }
}

bool cpu_core_is_in_interrupt_context(cpu_core_t *core) {
    return core->active_irqs != 0;
}

// sets the active proc for the core, ensuring that the current active proc is in a proper state if there is one
// and that the new proc is in a proper state to be activated.
// the new proc to activate must be assigned to the core already, or unassigned. this function will not assign
// a proc to a core, that must be done with cpu_core_add_proc() first.
// If there is a current active proc, it must already be in a yielding state before another proc can be set active
// If the new proc is NULL, the active proc is cleared, otherwise
// the new proc must be in a ready, paused, sleeping, or idle state to be activated
// the new proc must be resumed after calling this function, this function does not change the proc state
// if the new proc is the same as the current active proc, no changes are made and CODE_NO_CHANGE is returned
code_t cpu_core_active_proc_set(cpu_core_t *core, proc_t *proc) {
    validate(core != NULL);
    // proc can be NULL to clear the active proc

    if (core->active_proc == proc) {
        return CODE_NO_CHANGE;
    }

    if (proc != NULL) {
        if (proc->cpu_core != NULL && proc->cpu_core != core) {
            return error(CODE_INVALID_STATE, "cpu_core_active_proc_set: proc %x is not running on cpu core %i, it is assigned to core %i", proc->id, core->id, proc->cpu_core->id);
        }
        if (proc->status < PROC_STATUS_READY || proc->status > PROC_STATUS_YIELDING) {
            return error(CODE_INVALID_STATE, "cpu_core_active_proc_set: proc %x is not in a valid state (%d) to be activated", proc->id, proc->status);
        }
    }

    if (core->active_proc != NULL) {
        if (core->active_proc->status > PROC_STATUS_INIT && core->active_proc->status < PROC_STATUS_YIELDING) {
            return error(CODE_INVALID_STATE, "cpu_core_active_proc_set: active proc %x is not in a yielding state (%d) and cannot be preempted", core->active_proc->id, core->active_proc->status);
        }
    }

    core->active_proc = proc;

    if (proc->cpu_core == NULL) {
        proc->cpu_core = core;
    }

    return CODE_SUCCESS;
}

proc_t *cpu_core_active_proc_get(cpu_core_t *core) {
    if (core == NULL) {
        error(CODE_NULL_REF, "cpu_core_active_proc_get: core is NULL");
        return NULL;
    }
    return core->active_proc;
}

uint32_t *cpu_core_get_sp(void) {
    uint32_t sp;
    asm volatile("mov %0, sp" : "=r" (sp));
    return (uint32_t *)sp;
}

#endif

#if OS_CAPS(CORE_TIMED_FUNCS)

static bool __timed_funcs_initialized = false;

static void __init_cpu(void *args) {
    if (__timed_funcs_initialized) return;
    __timed_funcs_initialized = true;

    log_config_t log_cfg = LOG_CONFIG();
    log_cfg.tag = "timed_funcs_list";

    sortlist_config_t list_cfg = SORTLIST_CONFIG();
    debug_name_set(&list_cfg, "timed_funcs_list");
    list_cfg.item_type.datatype = DATATYPE_OBJECT;
    list_cfg.item_type.size_hint = sizeof(timed_func_t);
    list_cfg.compare = timed_func_compare;
    list_cfg.allow_duplicates = false;
    list_cfg.auto_sort = true;
    list_cfg.log_config = &log_cfg;

    for (uint8_t icpu = 0; icpu < BOARD_CPU_COUNT; icpu++) {
        for (uint8_t icore = 0; icore < BOARD_CPU_CORE_COUNT; icore++) {
            sortlist_init(&BOARD_LOCAL.cpu[icpu].cores[icore].timed_funcs, &list_cfg);
        }
    }
}

STARTUP_TASK(__init_cpu, SET_PRIORITY(PRIORITY_MAX, -8), NULL);

#endif

#endif