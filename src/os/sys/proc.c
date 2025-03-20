#include "t3/sys/proc.h"
#include "t3/core/log.h"


#if OS_CAPS(SYS_PROC)

static bool __handle_code(proc_t *proc, code_t code) {
    proc->retval = code;
    if (code != CODE_SUCCESS) {
        error(code, "proc %x failed with code: %i", proc->id, code);
        return false;
    }

    return true;
}


code_t proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, proc_handler_t init, proc_handler_t update, proc_handler_t dispose, proc_error_handler_t error_handler) {
    self->id = id;
    self->cpu = cpu;
    self->proc_init = init;
    self->proc_update = update;
    self->proc_dispose = dispose;
    self->proc_error = error_handler;
    self->retval = CODE_SUCCESS;
    self->state = PROC_STATE_INIT;
    self->impl = NULL;
    
    return hal_proc_init(self);
}

code_t proc_run_async(proc_t *self) {
    if (self->state != PROC_STATE_READY) {
        return error(CODE_INVALID_STATE, "proc %x is not ready to run with state: %i", self->id, self->state);
    } else {
        hal_proc_run_async(self);
    }

    return CODE_SUCCESS;
}

void proc_monitor(proc_t *self) {
    debug("monitoring proc %x...", self->id);
    self->state = PROC_STATE_RUNNING;

    if (self->proc_init != NULL && !__handle_code(self, self->proc_init(self))) {
        if_not_try(self->proc_init(self)) {
            proc_exit(self, self->retval);
            
            return;
        }
    }

    while (self->state < PROC_STATE_STOPPING) {
        if (self->state == PROC_STATE_STOPPED) {
            error(CODE_INVALID_STATE, "proc %x is stopped but still executing main loop", self->id);
            break;
        } else if (self->state == PROC_STATE_STOPPING) {
            proc_exit(self, self->retval);
            break;
        } else if (self->state == PROC_STATE_STOP_REQUESTED) {
            self->state = PROC_STATE_STOPPING;

            if (self->proc_dispose != NULL) {
                try(self->proc_dispose(self));
            } else {
                info("proc 0x%x has no dispose handler", self->id);
            }

            if (self->state != PROC_STATE_STOPPING) {
                warn("proc 0x%x state changed during dispose", self->id);
                self->state = PROC_STATE_STOPPING;
            }
        } else if (self->state == PROC_STATE_PAUSED) {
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

    // ensure state is accurate
    self->state = PROC_STATE_STOPPED;

    debug("async proc %x on core%i finished", self->id, self->cpu);
}

// called to immediately stop the proc without waiting for the next update or proc_dispose. can be safely called by the proc
// if it has already disposed itself, otherwise use proc_stop
code_t proc_exit(proc_t *self, code_t exit_code) {
    if (self->state > PROC_STATE_STOPPING) {
        return error(CODE_INVALID_STATE, "proc %x is already stopped", self->id);
    }
    debug("exiting proc %x with code: %i", self->id, exit_code);
    self->state = PROC_STATE_STOPPING;
    self->retval = exit_code;
    if (self->retval != CODE_SUCCESS) {
        error(self->retval, "proc %x exited with failure code %i", self->id, self->retval);
    }

    code_t hal_code = hal_proc_exit(self);

    if (hal_code != CODE_SUCCESS) {
        error(hal_code, "error inside hal_proc_exit", self->id);
    }

    if (self->state != PROC_STATE_STOPPED) {
        error(hal_code, "proc %x failed to stop inside hal_proc_exit", self->id);
        self->state = PROC_STATE_STOPPED;
    }

    return hal_code;
}

// requests the proc to gracefully stop on the next frame. proc_dispose will be called before the proc is stopped.
code_t proc_stop(proc_t *self) {
    if (!proc_is_running(self)) {
        return error(CODE_INVALID_STATE, "proc %x is not running", self->id);
    }

    self->state = PROC_STATE_STOP_REQUESTED;
    return CODE_SUCCESS;
}

void proc_sleep(proc_t *self, ticks_t ticks) {
    self->state = PROC_STATE_SLEEPING;
    hal_proc_sleep(self, ticks);
    self->state = PROC_STATE_RUNNING;
}

bool proc_is_running(proc_t *self) {
    return self->state > PROC_STATE_READY && self->state < PROC_STATE_STOPPED;
}

__attribute__((weak)) code_t hal_proc_exit(proc_t *self) {
    self->state = PROC_STATE_STOPPED;

    debug("proc %x exited with code: %i", self->id, self->retval);
    return CODE_SUCCESS;
}

__attribute__((weak)) code_t hal_proc_init(proc_t *self) {
    self->state = PROC_STATE_READY;
    return CODE_SUCCESS;
}

__attribute__((weak)) void hal_proc_sleep(proc_t *self, ticks_t ticks) {
    sleep_ticks(ticks);
}

#endif