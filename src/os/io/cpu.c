#include "t3/io/cpu.h"
#include "t3/hal/board.h"
#include "t3/io/irq.h"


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
    cpu->active_proc = NULL;
    cpu->entry_proc = NULL;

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
    return &BOARD_LOCAL.cpu[0];
#else
    error(CODE_UNSUPPORTED, "hal_cpu_get_current: multiple CPUs not supported or not implemented for this port");
    return NULL;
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

code_t cpu_core_run(cpu_core_t *core, code_t(*main)(void *args), void *args) {
    if (core->main != NULL) {
        return error(CODE_INVALID_STATE, "cpu core %i already has a main function: %p", core->id, core->main);
    }

    core->main = main;
    core->result = main(args);
    core->main = NULL;

    return CODE_SUCCESS;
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
        return CODE_SUCCESS;
    } else {
        return error(CODE_OUT_OF_MEMORY, "failed to add proc %x to cpu core %i", proc->id, core->id);
    }
}

code_t cpu_core_remove_proc(cpu_core_t *core, proc_t *proc) {
    validate(core != NULL);
    validate(proc != NULL);

    if (proc->cpu_core == core) {
        info("removing proc %x from cpu core %i", proc->id, core->id);
        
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
        }
    } else {
        return error(CODE_INVALID_STATE, "proc %x is not on cpu core %i", proc->id, core->id);
    }
}

bool cpu_core_is_in_interrupt_context(cpu_core_t *core) {
    return core->active_irqs != 0;
}

#endif

#endif