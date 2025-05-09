#include "t3/sys/proc.h"
#include "t3/core/log.h"
#include "t3/io/board.h"


#if OS_CAPS(SYS_PROC)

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
    self->proc_update = NULL;
    self->proc_dispose = NULL;
    self->proc_error = NULL;
    self->retval = CODE_IN_PROGRESS;
    self->status = PROC_STATUS_INIT;
    self->run_mode = PROC_RUN_MODE_ASYNCHRONOUS;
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

code_t proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, inst_num_t target_cpu_core, priority_t priority, proc_handler_t init, 
    proc_handler_t update, proc_handler_t dispose, proc_error_handler_t error_handler, void *state) {
    cpu_core_t *core = board_get_cpu_core(&BOARD_LOCAL, cpu, target_cpu_core);
    if (core == NULL) {
        return error(CODE_INVALID_PARAM, "invalid cpu/core combination: %i/%i", cpu, target_cpu_core);
    } 

    try_fail(__proc_reset(self));
    
    self->id = id;
    self->cpu_core = core;
    self->priority = priority;
    self->proc_init = init;
    self->proc_update = update;
    self->proc_dispose = dispose;
    self->proc_error = error_handler;
    self->state = state;

    // TODO: ipc_stream init
    
    if_try(hal_proc_init(self)) {
        if (self->status == PROC_STATUS_INIT) {
            self->status = PROC_STATUS_READY;
        }
        return CODE_SUCCESS;
    } else {
        __proc_reset(self);
        return error(CODE_ALLOC_FAIL, "failed to init proc %x", id);
    }
}

code_t proc_run_async(proc_t *self) {
    if (self->status != PROC_STATUS_READY) {
        return error(CODE_INVALID_STATE, "proc %x is not ready to run with status: %i", self->id, self->status);
    } else {
        if (self->proc_init != NULL) {
            try_fail(self->proc_init(self));
        }

        try_fail(hal_proc_run_async(self));
        try_fail(cpu_core_add_proc(self->cpu_core, self));

        if (self->status == PROC_STATUS_READY) {
            self->status = PROC_STATUS_RUNNING;
        }

        if (self->run_mode == PROC_RUN_MODE_SYNCHRONOUS) {
            // this will cause the proc to run in an infinite loop until it is stopped
            proc_monitor(self);
        }

        return CODE_SUCCESS;
    }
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


// called to immediately stop the proc without waiting for the next update or proc_dispose. can be safely called by the proc
// if it has already disposed itself, otherwise use proc_stop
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

    try(__proc_try_dispose(self));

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

void proc_sleep(proc_t *self, ticks_t ticks) {
    self->status = PROC_STATUS_SLEEPING;
    hal_proc_sleep(self, ticks);
    self->status = PROC_STATUS_RUNNING;
}

bool proc_is_running(proc_t *self) {
    return self->status > PROC_STATUS_READY && self->status < PROC_STATUS_STOPPED;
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