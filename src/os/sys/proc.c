#include "t3/sys/proc.h"
#include "t3/log.h"


static bool __handle_code(proc_t *proc, code_t code) {
    proc->retval = code;
    if (code != CODE_SUCCESS) {
        error(code, "proc %x failed with code: %i", proc->id, code);
        return false;
    }

    return true;
}


void proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, proc_entry_t entry) {
    self->id = id;
    self->cpu = cpu;
    self->entry = entry;
    self->retval = CODE_SUCCESS;
    self->state = PROC_STATE_INIT;
    self->impl = NULL;
    
    hal_proc_init(self);
}

void proc_run_async(proc_t *self) {
    if (self->state != PROC_STATE_READY) {
        error(CODE_INAVLID_STATE, "proc %x is not ready to run", self->id);
    } else {
        hal_proc_run_async(self);
    }
}

void proc_monitor(proc_t *self) {
    debug("monitoring proc %x...", self->id);
    self->state = PROC_STATE_RUNNING;

    if (!__handle_code(self, self->proc_init(self))) {
        proc_exit(self, self->retval);
        return;
    }

    while (self->state < PROC_STATE_STOPPING) {
        if (self->state == PROC_STATE_PAUSED) {
            nop();
            // debug("proc %x paused", self->id);
            continue;
        }
        code_t code = self->proc_update(self);
        if (!__handle_code(self, code)) {
            proc_exit(self, code);
            return;
        }
    }
 
    debug("async proc %x on core%i finished", self->id, self->cpu);
}

void proc_exit(proc_t *self, code_t exit_code) {
    if (self->state >= PROC_STATE_STOPPING) {
        error(CODE_INAVLID_STATE, "proc %x is already stopping", self->id);
        return;
    }
    self->state = PROC_STATE_STOPPING;
    self->retval = exit_code;
    debug("exiting proc %x with code: %i", self->id, exit_code);
    hal_proc_exit(self);

    if (self->state != PROC_STATE_STOPPED) {
        error(CODE_INAVLID_STATE, "proc %x failed to stop", self->id);
        self->state = PROC_STATE_STOPPED;
    }
}

__attribute__((weak)) void hal_proc_exit(proc_t *self) {
    self->state = PROC_STATE_STOPPED;

    debug("proc %x exited with code: %i", self->id, self->retval);
}

__attribute__((weak)) void hal_proc_init(proc_t *self) {
    self->state = PROC_STATE_READY;
}