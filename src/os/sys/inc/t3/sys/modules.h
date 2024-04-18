#pragma once

#include "t3/core.h"
#include "t3/sys/os.h"

typedef uint32_t mod_id_t;

typedef enum {
    MOD_STATE_UNLOADED,
    MOD_STATE_INITIALIZED,
    MOD_STATE_RUNNING,
    MOD_STATE_PAUSED,
    MOD_STATE_HALTED,
} module_state_t;

typedef struct __module {
    mod_id_t id;
    void *impl;
    sys_t *sys;
    module_state_t state;
    void(*init)(struct __module *mod, sys_t *sys);
    void(*start)(struct __module *mod);
    void(*update)(struct __module *mod);
    void(*stop)(struct __module *mod);
} module_t;

extern module_t *module_load();

void module_init(module_t *self, sys_t *sys);
void module_start(module_t *self);
void module_update(module_t *self);
void module_stop(module_t *self);