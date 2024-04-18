#include "t3/sys/modules.h"
#include "t3/log.h"

// void load_module(mod_id_t mod_id) {
//     debug("loading module: %i...", mod_id);
// }


void module_init(module_t *self, sys_t *sys) {
    self->sys = sys;
    self->state = MOD_STATE_INITIALIZED;

    if (self->init != NULL) {
        debug("initializing module %x", self->id);
        self->state = MOD_STATE_RUNNING;
        self->init(self, sys);
    } else {
        warn("module %x has no init function", self->id);
    }
}

void module_start(module_t *self) {
    self->state = MOD_STATE_RUNNING;
    
    if (self->start != NULL) {
        debug("starting module %x", self->id);
        self->start(self);
    } else {
        warn("module %x has no start function", self->id);
    }
}

void module_update(module_t *self) {
    if (self->update != NULL) {
        self->update(self);
    } else {
        warn("module %x has no update function", self->id);
    }
}

void module_stop(module_t *self) {
    self->state = MOD_STATE_HALTED;
    
    if ((self->state == MOD_STATE_RUNNING) || (self->state == MOD_STATE_PAUSED)) {
        self->state = MOD_STATE_HALTED;

        if (self->stop != NULL) {
            debug("stopping module %x", self->id);
            self->stop(self);
        } else {
            warn("module %x has no stop function", self->id);
        }
    } else {
        warn("module %x is not running", self->id);
    }
}