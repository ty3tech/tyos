#include "t3/sys/proc.h"
#include "t3/core/stream.h"
#include "t3/core/mem.h"
#include "t3/sys/scheduler.h"
#include "t3/core/log.h"
#include "t3/io/board.h"


#if OS_CAPS(SYS_PROC)

static idgen_t __idgen = {.__next_id = 1};
static code_t __proc_try_dispose(proc_t *self);

int proc_priority_compare(datatype_comparison_t *comparison) {
    proc_t *proc_a = (proc_t *)comparison->a;
    proc_t *proc_b = (proc_t *)comparison->b;

    return GET_PRIORITY(proc_a->priority, proc_b->priority);
}

static bool __handle_code(proc_t *proc, code_t code) {
    proc->retval = code;
    if (code != CODE_SUCCESS) {
        error(code, "proc %x failed with code: %i", proc->id, code);
        return false;
    }

    return true;
}

WEAK code_t hal_proc_reset(proc_t *self) {
    return CODE_UNHANDLED;
}

static code_t __proc_reset(proc_t *self) {
    if (self->status > PROC_STATUS_INIT && self->status < PROC_STATUS_DISPOSED && self->proc_dispose != NULL) {
        warn("proc %x is being reset and not in a disposed status (%d), disposing first", self->id, self->status);
        try_fail(__proc_try_dispose(self));
    }

    try_fail(hal_proc_reset(self));

    self->id = ID32_INVALID;
    self->cpu_core = NULL;
    self->proc_init = NULL;
    self->proc_start = NULL;
    self->proc_update = NULL;
    self->proc_stop = NULL;
    self->proc_dispose = NULL;
    self->proc_error = NULL;
    self->retval = CODE_IN_PROGRESS;
    self->status = PROC_STATUS_INIT;
    self->run_mode = PROC_RUN_MODE_ASYNCHRONOUS;
    self->in = NULL;
    self->out = NULL;
    self->err = NULL;
    self->state = NULL;
    self->impl = NULL;

    return CODE_SUCCESS;
}

static code_t __proc_try_dispose(proc_t *self) {
    if (self->proc_dispose != NULL) {
        if (self->status < PROC_STATUS_DISPOSED) {
            self->status = PROC_STATUS_DISPOSING;

            if_try(self->proc_dispose(self)) {
                self->status = PROC_STATUS_DISPOSED;
                info("proc %x successfully disposed", self->id);


                
                return CODE_SUCCESS;
            } else {
                if (self->status < PROC_STATUS_DISPOSING) {
                    // TODO: proc is trying to stay alive? add an option to allow this?
                }
                return error(_os_code, "proc %x failed to dispose with code: %d", self->id, _os_code);
            }
        } else {
            warn ("proc %x is already disposed", self->id);
        }
    }
    return CODE_UNHANDLED;
}

code_t proc_init(proc_t *self, proc_config_t *config) {
// code_t proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, inst_num_t target_cpu_core, priority_t priority, proc_handler_t init, 
//     proc_handler_t update, proc_handler_t dispose, proc_error_handler_t error_handler, void *state) {
    if (config == NULL) {
        config = &PROC_CONFIG();
    }

    cpu_core_t *core = config->target_cpu_core;
    
    if (core == NULL) {
        cpu_t *cpu = NULL;

        if (config->target_cpu_id.has_value) {
            cpu = board_get_cpu(&BOARD_LOCAL, config->target_cpu_id.value);
            validatecsf(cpu != NULL, CODE_NULL_REF, "invalid target_cpu_id: %i", config->target_cpu_id.value);
        }

        if (cpu == NULL) {
            if (config->target_cpu_core_num.has_value) {
                cpu = board_get_available_cpu(&BOARD_LOCAL);

                if (cpu != NULL) {
                    core = cpu_get_core(cpu, config->target_cpu_core_num.value);
                    // core = board_get_cpu_core(&BOARD_LOCAL, cpu, config->target_cpu_core_num.value);
                    validatecsf(core != NULL, CODE_NULL_REF, "proc_init: invalid cpu_core target: %i/%i", cpu->id, config->target_cpu_core_num.value);
                } else {
                    return error(CODE_NULL_REF, "proc_init: failed to find available cpu/core");
                }
            }
        }
        
        if (core == NULL) {
            // last attempt to find any available core to run on
            core = board_get_available_cpu_core(&BOARD_LOCAL);

            if (core == NULL) {
                return error(CODE_INVALID_PARAM, "proc_init: failed to find any available cpu_core and none was provided");
            } 
        }
    }

    try_fail(__proc_reset(self));
    
    self->name = config->name;
    self->id = NULLABLE_GET(config->proc_id, PROC_ID_INVALID);
    if (self->id == PROC_ID_INVALID) {
        self->id = idgen_next(&__idgen);
    }
    self->cpu_core = core;
    self->priority = config->priority;
    self->proc_init = config->init;
    self->proc_start = config->start;
    self->proc_update = config->update;
    self->proc_stop = config->stop;
    self->proc_dispose = config->dispose;
#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_exit);
#endif

    // the standard streams come from the config, or from the proc that creates this one
    proc_t *parent = PROC_CURRENT;
    if (parent == self) {
        parent = NULL;
    }
    self->in = config->in != NULL ? config->in : (parent != NULL ? parent->in : NULL);
    self->out = config->out != NULL ? config->out : (parent != NULL ? parent->out : NULL);
    self->err = config->err != NULL ? config->err : (parent != NULL ? parent->err : NULL);
    // not freed here: this may be memory that has never been a proc. they are freed
    // when a proc ends.
    self->argc = 0;
    self->argv = NULL;
    self->left_count = 0;
    self->left_bytes = 0;
    self->proc_error = config->error_handler;
    self->run_mode = config->run_mode;
    self->state = config->state;
    self->impl = config->impl;
    self->start_time = 0;
    self->cpu_time = 0;
    self->yield_time = 0;
    self->update_start = 0;
    self->yield_start = 0;
    self->cpu_credit = 0;

    if (self->name == NULL) {
        self->name = MALLOC0(12);
        snprintf(self->name, 12, "proc%x", self->id);
    }

    // TODO: ipc_stream init
    
    if_try(hal_proc_init(self)) {
        if (self->status != PROC_STATUS_READY) {
            if (self->status == PROC_STATUS_INIT) {
                self->status = PROC_STATUS_READY;
            } else {
                warn("proc_init: hal_proc_init set proc %x to unexpected status: %i", self->id, self->status);
            }
        }
        return CODE_SUCCESS;
    } else {
        __proc_reset(self);
        return error(CODE_ALLOC_FAIL, "failed to init proc %x", self->id);
    }
}

code_t proc_run_async(proc_t *self) {
    validatecs(self != NULL, CODE_NULL_REF, "proc_run_async: proc is NULL");
    validatecs(self->proc_start != NULL || self->proc_update != NULL, CODE_NULL_REF, "proc_run_async: proc must have at least a start or update handler, or both");

    if (self->status != PROC_STATUS_READY) {
        return error(CODE_INVALID_STATE, "proc %x is not ready to run with status: %i", self->id, self->status);
    }
    // TODO: this proc_init should be called by the scheduler, or the HAL when the core is started
    if (self->proc_init != NULL) {
        try_fail(self->proc_init(self));
    }

    // if the proc does not have a cpu_core assigned, we need to select one
    if (self->cpu_core == NULL) {
        self->cpu_core = board_get_available_cpu_core(&BOARD_LOCAL);

        if (self->cpu_core == NULL) {
            return error(CODE_RESOURCE_UNAVAILABLE, "hal_proc_run_async: no available cpu core for proc %x", self->id);
        }
    }

    uint8_t core_num = self->cpu_core->core_num;

#if !OS_CAPS(SYS_SCHEDULER)
    // if the scheduler is not enabled, core0 is reserved exclusively for the main OS loop
    if (core_num == 0) {
        return error(CODE_INVALID_ACTION, "hal_proc_run_async: proc %x cannot run on core 0, it is reserved for the main OS loop", self->id);
    }
#endif

#if OS_CAPS(SYS_SCHEDULER)
    sys_scheduler_t *sched = sys_scheduler_find_by_core_num(core_num);

    if (sched == NULL) {
        return error(CODE_NULL_REF, "hal_proc_run_async: core %i has no scheduler assigned", core_num);
    }

    try_fail(cpu_core_add_proc(self->cpu_core, self));
    
    if (!sys_scheduler_is_running(sched)) {
        info("hal_proc_run_async: added proc %p to scheduler %p which is not running on core%i, starting now", self->id, sched, core_num);
        if_not_try(hal_proc_run_async(self)) {
            cpu_core_remove_proc(self->cpu_core, self);
            return error(_os_code, "hal_proc_run_async: failed to run proc %x on core %i", self->id, core_num);
        }
    } else {
        // should not reach here, this should only be run by the first proc added
        // to the core, so the scheduler should not be running yet
        // error(CODE_INVALID_STATE, "scheduler %p is already running on core%i", sched, core_num);
        info("hal_proc_run_async: added proc %p to scheduler %p which is already running on core%i", self->id, sched, core_num);
    }
#else
    cpu_core_active_proc_set(self->cpu_core, self);
    debug("running proc %x synchronously on core%i...", self->id, CPU_CORE_CURRENT_NUM);
    proc_monitor(self);
#endif

    // if (self->cpu_core->procs.count > 0) {
    //     return error(CODE_INVALID_STATE, "hal_proc_run_async: core %i has running procs", core_num);
    // } else if (self->cpu_core->main != NULL) {
    //     return error(CODE_INVALID_STATE, "hal_proc_run_async: core %i already has a main function: %p", core_num, self->cpu_core->main);
    // } else if (cpu_core_is_active(self->cpu_core)) {
    //     return error(CODE_INVALID_STATE, "hal_proc_run_async: core %i is already active", core_num);
    // }

    // try_fail(hal_proc_run_async(self));
    // try_fail(cpu_core_add_proc(self->cpu_core, self));

    // if (self->status == PROC_STATUS_READY) {
    //     self->status = PROC_STATUS_RUNNING;
    // }

    // if (self->run_mode == PROC_RUN_MODE_SYNCHRONOUS) {
    //     // this will cause the proc to run in an infinite loop until it is stopped
    //     proc_monitor(self);
    // }

    return CODE_SUCCESS;
}

code_t proc_monitor_async(proc_t *self) {
    if (self->status == PROC_STATUS_DISPOSED) {
        return error(CODE_INVALID_STATE, "proc %x is disposed", self->id);
    } else if (self->status == PROC_STATUS_DISPOSING) {
        if (from_ticks(self->last_status_change, TIME_PREC_MS) > 1000) {
            warn("proc %x is taking too long to dispose, forcing exit", self->id);
            return proc_exit(self, CODE_DISPOSED);
        } else {
            info("proc %x is disposing", self->id);
            return CODE_IN_PROGRESS;
        }
    } else if (self->status == PROC_STATUS_READY) {
        return error(CODE_INVALID_STATE, "proc_monitor_async: proc %x is not yet running", self->id);
    } else if (self->status == PROC_STATUS_STARTING) {
        warn("proc_monitor_async: proc %x is starting but not running yet", self->id);
        return CODE_NO_CHANGE;
    } else if (self->status == PROC_STATUS_STOPPED) {
        return error(CODE_INVALID_STATE, "proc %x is stopped but still executing main loop", self->id);
    } else if (self->status == PROC_STATUS_STOPPING) {
        return proc_exit(self, self->retval);
    } else if (self->status == PROC_STATUS_STOP_REQUESTED) {
        self->status = PROC_STATUS_STOPPING;

        if (self->proc_stop != NULL) {
            try(self->proc_stop(self));
        } else {
            info("proc 0x%x has no stop handler", self->id);
        }

        if (self->status != PROC_STATUS_STOPPING) {
            warn("proc 0x%x status changed during stop to: %d", self->id, self->status);
            if (self->status < PROC_STATUS_STOPPING) {
                // TODO: proc is trying to stay alive? add an option to allow this?
            }
            self->status = PROC_STATUS_STOPPING;
        }
    } else if (self->status == PROC_STATUS_PAUSED) {
        nop();
        // debug("proc %x paused", self->id);
        return CODE_NO_CHANGE;
    } else if (self->status == PROC_STATUS_RUNNING || self->status == PROC_STATUS_IDLE) {
        // normal main loop path
        if (self->status == PROC_STATUS_IDLE) {
            // TODO: necessary? scheduler should handle making use of idle time...
            // really, IDLE should mean it's ready to restart the update handler,
            // and RUNNING should mean it's in the middle of an update and has been interrupted
            // by the scheduler, so it should continue where it left off
            // sleep_ms(10);
        }
        if (self->proc_update != NULL) {
            if_not_try(self->proc_update(self)) {
                code_t handle_code = _os_code;
                if (self->proc_error != NULL) {
                    handle_code = self->proc_error(self, handle_code);
                }

                if (handle_code != CODE_SUCCESS) {
                    try(proc_stop(self));
                }
                try(proc_exit(self, handle_code));
                return _os_code;
            }
        } else {
            warn("proc 0x%x has no update handler, killing it", self->id);
            try(proc_stop(self));
        }
    } else {
        warn("proc 0x%x has unknown or unexpected status: %d", self->id, self->status);
    }

    return CODE_SUCCESS;
}

void proc_monitor(proc_t *self) {
    debug("monitoring proc %x...", self->id);
    self->status = PROC_STATUS_RUNNING;

    // if (self->proc_init != NULL && !__handle_code(self, self->proc_init(self))) {
    //     if_not_try(self->proc_init(self)) {
    //         proc_exit(self, self->retval);
            
    //         return;
    //     }
    // }

    while (self->status < PROC_STATUS_STOPPING) {
        if (self->status == PROC_STATUS_STOPPED) {
            error(CODE_INVALID_STATE, "proc %x is stopped but still executing main loop", self->id);
            break;
        } else if (self->status == PROC_STATUS_STOPPING) {
            proc_exit(self, self->retval);
            break;
        } else if (self->status == PROC_STATUS_STOP_REQUESTED) {
            self->status = PROC_STATUS_STOPPING;


            if (self->proc_stop != NULL) {
                try(self->proc_stop(self));
            } else {
                info("proc 0x%x has no stop handler", self->id);
            }

            if (self->status != PROC_STATUS_STOPPING) {
                warn("proc 0x%x status changed during stop to: %d", self->id, self->status);
                if (self->status < PROC_STATUS_STOPPING) {
                    // TODO: proc is trying to stay alive? add an option to allow this?
                }
                self->status = PROC_STATUS_STOPPING;
            }
        } else if (self->status == PROC_STATUS_PAUSED) {
            nop();
            // debug("proc %x paused", self->id);
            continue;
        } else {
            // normal main loop path
            if (self->proc_update != NULL) {
                if_not_try(self->proc_update(self)) {
                    code_t handle_code = _os_code;
                    if (self->proc_error != NULL) {
                        handle_code = self->proc_error(self, handle_code);
                    }

                    if (handle_code != CODE_SUCCESS) {
                        try(proc_stop(self));
                    }
                    try(proc_exit(self, handle_code));
                    return;
                }
            } else {
                warn("proc 0x%x has no update handler, killing it", self->id);
                try(proc_stop(self));
            }
        }
    }

    // ensure status is accurate
    if (self->status < PROC_STATUS_STOPPED) {
        self->status = PROC_STATUS_STOPPED;

        debug("async proc %x on core%i stopped", self->id, self->cpu_core->id);
    }

    __proc_try_dispose(self);
}

code_t proc_start(proc_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->proc_start != NULL, CODE_NULL_REF);
    validatecsf(self->status > PROC_STATUS_INIT && self->status < PROC_STATUS_RUNNING, CODE_INVALID_STATE, "proc %x is not ready to start with status: %i", self->id, self->status);
    self->status = PROC_STATUS_STARTING;
    self->start_time = hal_get_ticks();
    self->update_start = hal_get_ticks();
    if_try(self->proc_start(self)) {
        if (self->status == PROC_STATUS_STARTING) {
            // proc did not change it's status, so we assume it is now running
            self->status = PROC_STATUS_RUNNING;
        }
        return CODE_SUCCESS;
    } else {
        code_t handle_code = _os_code;
        if (self->proc_error != NULL) {
            handle_code = self->proc_error(self, handle_code);
        }

        if (handle_code != CODE_SUCCESS) {
            try(proc_stop(self));
        }
        try(proc_exit(self, handle_code));
        return _os_code;
    }
}

code_t proc_update(proc_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->proc_update != NULL, CODE_NULL_REF);
    validatec(self->status == PROC_STATUS_RUNNING, CODE_INVALID_STATE);
    return self->proc_update(self);
}

static code_t __proc_yield(proc_t *self) {
    if (!proc_is_active(self)) {
        return error(CODE_INVALID_STATE, "proc %x is not active, cannot yield", self->id);
    }
    self->status = PROC_STATUS_YIELDING;
    ticks_t time_slice = hal_get_ticks() - self->update_start;
    self->cpu_time += time_slice;

    if (CFG_SYS_PROC_MAX_CPU_TIME_SLICE_TICKS > 0) {
        int64_t credit = (int64_t)time_slice - CFG_SYS_PROC_MAX_CPU_TIME_SLICE_TICKS;
        self->cpu_credit += credit;
    }

    self->update_start = 0;
    self->yield_start = hal_get_ticks();
    return CODE_SUCCESS;
}

code_t proc_yield() {
    if (PROC_CURRENT != NULL) {
        return __proc_yield(PROC_CURRENT);
    }
    return CODE_UNHANDLED;
}

code_t __proc_resume(proc_t *self) {
    if (self->status != PROC_STATUS_YIELDING) {
        return error(CODE_INVALID_STATE, "proc %x is not yielding, cannot resume", self->id);
    }
    self->status = PROC_STATUS_RESUMING;
    self->yield_time += hal_get_ticks() - self->yield_start;
    self->yield_start = 0;
    self->update_start = hal_get_ticks();
    return CODE_SUCCESS;
}

code_t proc_resume() {
    if (PROC_CURRENT != NULL) {
        return __proc_resume(PROC_CURRENT);
    }
    return CODE_UNHANDLED;
}

// called to immediately stop the proc without waiting for the next update or proc_dispose. can be safely called by the proc
// if it has already disposed itself, otherwise use proc_stop
// who an allocation is accounted to: the proc that is running. an interrupt works for the
// system, whatever it interrupted.
static void *__mem_owner(void) {
    cpu_core_t *core = CPU_CORE_CURRENT;
    if (core == NULL || cpu_core_is_in_interrupt_context(core)) {
        return NULL;
    }
    return core->active_proc;
}

void proc_install_mem_owner() {
    mem_set_owner_provider(__mem_owner);
}

void *proc_alloc(proc_t *self, size_t size) {
    if (self == NULL || size == 0) {
        return NULL;
    }
    return mem_alloc_owned(self, size);
}

void proc_free(proc_t *self, void *ptr) {
    if (ptr != NULL) {
        FREE(ptr);
    }
}

void proc_mem_stats(proc_t *self, mem_owner_stats_t *out_stats) {
    mem_owner_stats(self, out_stats);
}

// the proc has ended: its own memory goes, and what else was allocated while it ran is
// counted and handed to the system
static void __proc_release_mem(proc_t *self) {
    mem_owner_stats_t stats;
    mem_owner_stats(self, &stats);

    len_t freed = mem_free_owned(self);
    self->left_count = stats.count - stats.owned_count;
    self->left_bytes = stats.bytes - stats.owned_bytes;
    mem_disown(self);

    if (freed > 0 || self->left_count > 0) {
        info("proc %x (%s) ended: freed %u allocations of its own (%u bytes). %u allocations (%u bytes) made while it ran are still there.",
            self->id, self->name, (unsigned int)freed, (unsigned int)stats.owned_bytes, (unsigned int)self->left_count, (unsigned int)self->left_bytes);
    }
}

static void __proc_free_args(proc_t *self) {
    if (self->argv != NULL) {
        for (int i = 0; i < self->argc; i++) {
            if (self->argv[i] != NULL) {
                FREE(self->argv[i]);
            }
        }
        FREE(self->argv);
    }
    self->argv = NULL;
    self->argc = 0;
}

code_t proc_set_args(proc_t *self, int argc, char **argv) {
    validatec(self != NULL, CODE_NULL_REF);
    __proc_free_args(self);
    if (argc <= 0 || argv == NULL) {
        return CODE_SUCCESS;
    }

    self->argv = MALLOC0(sizeof(char *) * argc);
    if (self->argv == NULL) {
        return error(CODE_ALLOC_FAIL, "proc_set_args: failed to allocate %d arguments", argc);
    }
    self->argc = argc;
    for (int i = 0; i < argc; i++) {
        const char *arg = argv[i] != NULL ? argv[i] : "";
        len_t len = strlen(arg);
        self->argv[i] = MALLOC(len + 1);
        if (self->argv[i] == NULL) {
            __proc_free_args(self);
            return error(CODE_ALLOC_FAIL, "proc_set_args: failed to allocate argument %d", i);
        }
        memcpy(self->argv[i], arg, len + 1);
    }
    return CODE_SUCCESS;
}

const char *proc_arg(proc_t *self, int index, const char *def) {
    if (self == NULL || index < 0 || index >= self->argc || self->argv == NULL) {
        return def;
    }
    return self->argv[index];
}

static code_t __proc_printv(stream_t *stream, bool newline, const char *format, va_list valist) {
    if (stream == NULL) {
        return CODE_UNHANDLED;
    }
    try_fail(stream_write_strv(stream, false, format, valist));
    if (newline) {
        // a terminal needs CR LF, the stream of a terminal adds the CR
        try_fail(stream_write_str(stream, "\n", false));
    }
    return CODE_SUCCESS;
}

code_t proc_print(proc_t *self, const char *format, ...) {
    validatec(self != NULL, CODE_NULL_REF);
    va_list valist;
    va_start(valist, format);
    code_t result = __proc_printv(self->out, false, format, valist);
    va_end(valist);
    return result;
}

code_t proc_println(proc_t *self, const char *format, ...) {
    validatec(self != NULL, CODE_NULL_REF);
    va_list valist;
    va_start(valist, format);
    code_t result = __proc_printv(self->out, true, format, valist);
    va_end(valist);
    return result;
}

code_t proc_eprintln(proc_t *self, const char *format, ...) {
    validatec(self != NULL, CODE_NULL_REF);
    va_list valist;
    va_start(valist, format);
    code_t result = __proc_printv(self->err, true, format, valist);
    va_end(valist);
    return result;
}

vlen_t proc_read(proc_t *self, void *buf, len_t size) {
    validatec(self != NULL, CODE_NULL_REF);
    if (self->in == NULL || buf == NULL || size == 0) {
        return 0;
    }
    if (!stream_can_read(self->in)) {
        return 0;
    }

    // byte by byte: every stream has read_byte, and it never waits for more than is there
    byte_t *dest = buf;
    len_t n = 0;
    while (n < size && self->in->can_read(self->in)) {
        if (self->in->read_byte(self->in, dest + n) != CODE_SUCCESS) {
            break;
        }
        n++;
    }
    return n;
}

bool proc_in_ended(proc_t *self) {
    return self != NULL && self->in != NULL && stream_is_ended(self->in);
}

code_t proc_exit(proc_t *self, code_t exit_code) {
    if (self->status > PROC_STATUS_STOPPING) {
        return error(CODE_INVALID_STATE, "proc %x is already stopped", self->id);
    }
    debug("exiting proc %x with code: %i", self->id, exit_code);
    self->status = PROC_STATUS_STOPPING;
    self->retval = exit_code;
    if (self->retval != CODE_SUCCESS) {
        error(self->retval, "proc %x exited with failure code %i", self->id, self->retval);
    }

    code_t hal_code = hal_proc_exit(self);

    if (hal_code != CODE_SUCCESS) {
        error(hal_code, "error inside hal_proc_exit", self->id);
    }

    if (self->status != PROC_STATUS_STOPPED) {
        error(hal_code, "proc %x failed to stop inside hal_proc_exit", self->id);
        self->status = PROC_STATUS_STOPPED;
    }

#if OS_CAPS(CORE_EVENTS)
    // tell whoever waits for the exit code, while the proc is still intact
    event_emit(&self->on_exit, self, NULL);
    event_dispose(&self->on_exit);
    event_init(&self->on_exit);
#endif

    try(__proc_try_dispose(self));
    __proc_free_args(self);
    __proc_release_mem(self);

    return hal_code;
}

// requests the proc to gracefully stop on the next frame. proc_dispose will be called before the proc is stopped.
code_t proc_stop(proc_t *self) {
    if (!proc_is_running(self)) {
        return error(CODE_INVALID_STATE, "proc %x is not running", self->id);
    }

    self->status = PROC_STATUS_STOP_REQUESTED;
    return CODE_SUCCESS;
}

code_t proc_request_exit(proc_t *self, code_t exit_code) {
    validatec(self != NULL, CODE_NULL_REF);
    // also a proc that is ready but has not been started yet: it is ended before it runs
    if (self->status < PROC_STATUS_READY || self->status >= PROC_STATUS_STOPPED) {
        return error(CODE_INVALID_STATE, "proc %x is not running", self->id);
    }
    if (self->status >= PROC_STATUS_STOP_REQUESTED) {
        // already on its way out, the first code stays
        return CODE_NO_CHANGE;
    }

    self->retval = exit_code;
    self->status = PROC_STATUS_STOP_REQUESTED;
    return CODE_SUCCESS;
}

code_t proc_stop_wait(proc_t *self, ticks_t timeout) {
    try_fail(proc_stop(self));

    // Wait for the process to stop or timeout
    ticks_t start = get_ticks();
    while (proc_is_running(self)) {
        if (get_ticks() - start > timeout) {
            return error(CODE_TIMEOUT, "failed to gracefully stop proc %i after %li ticks", self->id, timeout);
        }
        sleep_time(1, TIME_PREC_MS);
    }

    return CODE_SUCCESS;
}

code_t proc_stop_exit(proc_t *self, ticks_t timeout, code_t exit_code) {
    if_not_try(proc_stop_wait(self, timeout)) {
        error(_os_code, "forcefully exiting proc %i with code %i", self->id, exit_code);
        try_fail(proc_exit(self, exit_code));
    }

    return proc_exit(self, exit_code);
}

void proc_sleep(proc_t *self, ticks_t ticks) {
    self->status = PROC_STATUS_SLEEPING;
    hal_proc_sleep(self, ticks);
    self->status = PROC_STATUS_RUNNING;
}

bool proc_is_running(proc_t *self) {
    return self->status > PROC_STATUS_READY && self->status < PROC_STATUS_STOPPED;
}

bool proc_is_active(proc_t *self) {
    return self->status > PROC_STATUS_INIT && self->status < PROC_STATUS_YIELDING;
}

__attribute__((weak)) code_t hal_proc_exit(proc_t *self) {
    self->status = PROC_STATUS_STOPPED;

    debug("proc %x exited with code: %i", self->id, self->retval);
    return CODE_SUCCESS;
}

__attribute__((weak)) code_t hal_proc_init(proc_t *self) {
    self->status = PROC_STATUS_READY;
    return CODE_SUCCESS;
}

__attribute__((weak)) void hal_proc_sleep(proc_t *self, ticks_t ticks) {
    sleep_ticks(ticks);
}

#endif