#include "t3/sys/modules.h"
#include "t3/sys/os.h"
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
        self->init();
    } else {
        warn("module %x has no init function", self->id);
    }
}

void module_start(module_t *self) {
    self->state = MOD_STATE_RUNNING;
    
    if (self->start != NULL) {
        debug("starting module %x", self->id);
        self->start();
    } else {
        warn("module %x has no start function", self->id);
    }
}

void module_update(module_t *self) {
    if (self->update != NULL) {
        self->update();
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
            self->stop();
        } else {
            warn("module %x has no stop function", self->id);
        }
    } else {
        warn("module %x is not running", self->id);
    }
}

code_t module_get_comm_streams(module_t *self, stream_t **send, stream_t **recv) {
    if (self->get_comm_streams != NULL) {
        code_t code = self->get_comm_streams(send, recv);

        if (code != CODE_SUCCESS) {
            warn("module %x failed to get comm streams with code: %i", self->id, code);
            return code;
        } else {
            debug("module %x got comm streams", self->id);
            return CODE_SUCCESS;
        }
    } else {
        warn("module %x has no get_comm_streams function", self->id);
    }

    return -1;
}