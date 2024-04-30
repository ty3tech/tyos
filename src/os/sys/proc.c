#include "t3/sys/proc.h"
#include "t3/log.h"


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

void proc_exit(proc_t *self) {
    hal_proc_exit(self);
}

__attribute__((weak)) void hal_proc_exit(proc_t *self) {
    self->state = PROC_STATE_STOPPED;

    debug("proc %x exited with code: %i", self->id, self->retval);
}

__attribute__((weak)) void hal_proc_init(proc_t *self) {
    self->state = PROC_STATE_READY;
}