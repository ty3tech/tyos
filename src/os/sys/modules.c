#include "t3/sys/modules.h"
#include "t3/sys/kernel.h"
#include "t3/core/log.h"
#include "t3/core/mem.h"
#include "t3/containers/arraylist.h"


#if OS_CAPS(SYS_MODULES)


typed_array_impl(module_init_param, module_init_param)
typed_array_impl(module_requirement, module_requirement)



// void load_module(mod_id_t mod_id) {
//     debug("loading module: %i...", mod_id);
// }

static arraylist_t *__modreg = NULL;
static slen_t __loaded_mod_count = 0;
static slen_t __started_mod_count = 0;


// static void __module_register(void *args) {
//     if (__modreg == NULL) {
//         debug("initializing module registry array");
//         // __modreg = arraylist_create(DATATYPE_OBJECT, 2, true);
//         __modreg = alloc_std.alloc(sizeof(arraylist_t));
//         arraylist_config_t args = ARRAYLIST_CONFIG();
//         args.debug_name = "module_reg";
//         args.item_type.datatype = DATATYPE_OBJECT;
//         args.item_type.size_hint = sizeof(module_reg_t);
//         args.mem = &alloc_std;
//         arraylist_init(__modreg, &args);
//     }

//     // clone a copy of the module registration so it doesn't get overwritten
//     // we will free it when done initializing
//     // TODO: the reason for the allocs here so that the registration data can be freed 
//     // after the module is loaded. if we declare it ahead of time, it will take space in memory forever
//     // so it's a tradeoff between memory and speed
//     module_reg_t *reg = (module_reg_t *)args;
    
//     arraylist_add(__modreg, reg);

// }

code_t module_register(module_reg_t reg) {
    if (__modreg == NULL) {
        debug("initializing module registry array");
        // __modreg = arraylist_create(DATATYPE_OBJECT, 2, true);
        __modreg = MALLOC0(sizeof(arraylist_t));
        // __modreg = mem->alloc(sizeof(arraylist_t));
        arraylist_config_t args = ARRAYLIST_CONFIG();
        debug_name_set(&args, "module_reg");
        args.item_type.datatype = DATATYPE_OBJECT;
        args.item_type.size_hint = sizeof(module_reg_t);
        // args.mem = &alloc_std;
        arraylist_init(__modreg, &args);
    }

    for (int i = 0; i < __modreg->count; i++) {
        module_reg_t *existing = (module_reg_t *)arraylist_get(__modreg, i);
        if (existing->module->id == reg.module->id) {
            return error(CODE_KEY_EXISTS, "module with id %x (%s) is already registered", existing->module->id, debug_name_get(existing->module));
        }
    }

    module_reg_t *sreg = __modreg->base.mem->alloc(sizeof(module_reg_t));
    *sreg = reg;
    debug("registering module: name=%s, id=0x%x", debug_name_get(reg.module), reg.module->id);
    return arraylist_add(__modreg, sreg);
    // add_startup_task(__module_register, PRIORITY_MIN, "module_register", sreg);
}

void module_register_handler(void *args) {
    if (args == NULL) {
        error(CODE_INVALID_ARGS, "module_register_handler: args is NULL");
        return;
    }

    module_register(*(module_reg_t *)args);
}

static code_t __module_proc_init(proc_t *proc) {
    module_t *module = (module_t *)proc->impl;
    if (module == NULL) {
        return error(CODE_NULL_REF, "__module_proc_init: proc impl is NULL");
    }
    return module_update(module);
}

static code_t __module_proc_start(proc_t *proc) {
    module_t *module = (module_t *)proc->impl;
    if (module == NULL) {
        return error(CODE_NULL_REF, "__module_proc_start: proc impl is NULL");
    }
    return module_start(module);
}

static code_t __module_proc_update(proc_t *proc) {
    module_t *module = (module_t *)proc->impl;
    if (module == NULL) {
        return error(CODE_NULL_REF, "__module_proc_update: proc impl is NULL");
    }
    return module_update(module);
}

// the proc was asked to end: the module gets to stop what it is doing
static code_t __module_proc_stop(proc_t *proc) {
    module_t *module = (module_t *)proc->impl;
    if (module == NULL) {
        return error(CODE_NULL_REF, "__module_proc_stop: proc impl is NULL");
    }
    if (module->stop != NULL) {
        debug("stopping module %s", debug_name_get(module));
        try(module->stop(module));
    }
    module->state = MOD_STATE_HALTED;
    return CODE_SUCCESS;
}

// the proc has ended: the module releases what it holds and can be launched again
static code_t __module_proc_dispose(proc_t *proc) {
    module_t *module = (module_t *)proc->impl;
    if (module == NULL) {
        return error(CODE_NULL_REF, "__module_proc_dispose: proc impl is NULL");
    }
    if (module->dispose != NULL) {
        try(module_dispose(module));
    }
    module->state = MOD_STATE_UNLOADED;
    return CODE_SUCCESS;
}

static module_reg_t *__find_reg(module_t *module) {
    if (__modreg == NULL) {
        return NULL;
    }
    for (int i = 0; i < __modreg->count; i++) {
        module_reg_t *reg = (module_reg_t *)arraylist_get(__modreg, i);
        if (reg != NULL && reg->module == module) {
            return reg;
        }
    }
    return NULL;
}

len_t module_registered_count() {
    return __modreg == NULL ? 0 : __modreg->count;
}

const module_reg_t *module_get_reg(index_t index) {
    if (__modreg == NULL || index < 0 || index >= __modreg->count) {
        return NULL;
    }
    return (module_reg_t *)arraylist_get(__modreg, index);
}

const char *module_get_name(const module_reg_t *reg) {
    if (reg == NULL || reg->module == NULL) {
        return NULL;
    }
    return reg->name != NULL ? reg->name : debug_name_get(reg->module);
}

module_t *module_find(const char *name) {
    if (name == NULL || __modreg == NULL) {
        return NULL;
    }
    for (int i = 0; i < __modreg->count; i++) {
        module_reg_t *reg = (module_reg_t *)arraylist_get(__modreg, i);
        const char *reg_name = module_get_name(reg);
        if (reg_name != NULL && strcmp(reg_name, name) == 0) {
            return reg->module;
        }
    }
    return NULL;
}

bool module_is_loaded(module_t *self) {
    return self != NULL && self->state != MOD_STATE_UNLOADED && self->state != MOD_STATE_ERROR;
}

// gives the proc of an initialized module to the scheduler of its core
static code_t __module_attach(module_t *module) {
    return cpu_core_add_proc(module->proc->cpu_core, module->proc);
}

static void __module_attach_callback(timed_func_t *timer) {
    module_t *module = (module_t *)timer->state;
    if (module == NULL || module->proc == NULL) {
        error(CODE_NULL_REF, "__module_attach_callback: no module or proc");
        return;
    }
    if_not_try(__module_attach(module)) {
        // it will never run. end it the way a running module ends, so that whoever waits
        // for it (a shell with it in the foreground) is told.
        code_t attach_code = _os_code;
        error(attach_code, "failed to hand module %s to the scheduler", debug_name_get(module));
        try(proc_exit(module->proc, attach_code));
        module->state = MOD_STATE_ERROR;
    }
}

// load and init, without handing the proc to the scheduler
static code_t __module_init(module_t *self, sys_t *sys, module_reg_t *reg, const module_launch_t *opts);

static code_t __module_load_init(module_t *module, sys_t *sys, module_reg_t *reg, const module_launch_t *opts) {
    code_t result = CODE_UNHANDLED;
    module->sys = sys;

    if (module->load == NULL) {
        return error(CODE_UNIMPLEMENTED, "module %s has no load function", debug_name_get(module));
    }

    debug("loading module %s", debug_name_get(module));
    result = module->load(module);
    if (FAILURE) {
        return error(result, "failed to load module %s", debug_name_get(module));
    }

    return __module_init(module, sys, reg, opts);
}

code_t module_launch(module_t *self, const module_launch_t *opts) {
    validate(self != NULL);

    module_reg_t *reg = __find_reg(self);
    if (reg == NULL) {
        return error(CODE_NOT_FOUND, "module_launch: module %s is not registered", debug_name_get(self));
    }
    if (module_is_loaded(self)) {
        return error(CODE_INVALID_STATE, "module_launch: module %s is already loaded", debug_name_get(self));
    }
    if (self->proc != NULL && self->proc->status > PROC_STATUS_INIT && self->proc->status < PROC_STATUS_DISPOSED) {
        // it has ended but its proc is not through its exit yet
        return error(CODE_INVALID_STATE, "module_launch: the last run of module %s has not finished ending", debug_name_get(self));
    }

    code_t result = __module_load_init(self, &sys, reg, opts);
    if (FAILURE) {
        self->state = MOD_STATE_ERROR;
        if (self->proc != NULL) {
            // the proc was set up but never handed to the scheduler: put it away, or the
            // module would look like it is still ending and could not be launched again
            proc_set_args(self->proc, 0, NULL);
            self->proc->retval = result;
            self->proc->status = PROC_STATUS_DISPOSED;
        }
        return result;
    }

#if OS_CAPS(IO_CPU)
    if (self->proc->cpu_core != CPU_CORE_CURRENT) {
        self->state = MOD_STATE_ERROR;
        return error(CODE_INVALID_STATE, "module_launch: module %s runs on core%i, launch it from there", debug_name_get(self), self->proc->cpu_core->id);
    }
#endif

    // this is usually called from inside the update of another proc, while the scheduler
    // walks its list of procs. the list is changed at the start of the next frame.
    id32_t timer_id = os_timed_func(ID32_INVALID, TIMED_TRIGGER_REL_FRAME, TIMED_ARGS_FRAME(1),
        TIMED_REPEAT_NONE, TIMED_ARGS_NONE, PRIORITY_DEFAULT, __module_attach_callback, self);
    if (timer_id == ID32_INVALID) {
        self->state = MOD_STATE_ERROR;
        return error(CODE_OPERATION_FAIL, "module_launch: failed to schedule the start of module %s", debug_name_get(self));
    }

    return CODE_SUCCESS;
}

code_t module_exit(module_t *self, code_t exit_code) {
    validate(self != NULL);
    if (!module_is_loaded(self) || self->proc == NULL) {
        return error(CODE_INVALID_STATE, "module_exit: module %s is not running", debug_name_get(self));
    }
    return proc_request_exit(self->proc, exit_code);
}

static void __load_module(void *value, index_t i, void *args) {
    sys_t *sys = args;
    module_reg_t *reg = (module_reg_t *)value;
    module_t *module = reg->module;
    module->sys = sys;
    sys->modules[i] = NULL;

    if (reg->manual_start) {
        // only registered. it runs when something calls module_launch.
        debug("module %s is registered for manual start", module_get_name(reg));
        return;
    }

    if (reg->init_delay.has_value) {
        // TODO: delayed loading
    }

    code_t result = __module_load_init(module, sys, reg, NULL);
    if (!FAILURE) {
        result = __module_attach(module);
    }

    if (FAILURE) {
        warn("failed to load module %s with code: %i", debug_name_get(module), result);
        module->state = MOD_STATE_ERROR;
        return;
    }

    sys->modules[i] = module;

#if OS_CAPS(SYS_SYSCOM)
    stream_t *comm_send, *comm_receive;
    code_t code = module_get_comm_streams(module, &comm_send, &comm_receive);

    if (code != CODE_SUCCESS) {
        // this should fail eventually when all modules have comm
        warn("failed to get comm streams from module with code: %i", code);
    } else {
        syscomm_add_module(&sys->comm, module, comm_send, comm_receive);
    }
#endif

    __loaded_mod_count++;
}

code_t load_registered_modules(sys_t *sys) {
    debug("loading registered modules");

    // TODO: wrap modules in a proc?
    
    if (__modreg == NULL || __modreg->count == 0) {
        return error(CODE_INVALID_STATE, "no modules registered");
    }

    // a module of the build may register more than one program, so more is fine
    if (__modreg->count < REGISTERED_MODULES_COUNT) {
        error(CODE_INVALID_STATE, "%u modules registered, expected at least %u", __modreg->count, REGISTERED_MODULES_COUNT);
    }
    
    // sys->modules has a slot per registry entry, NULL for one that was not started at boot
    sys->modules = mem->alloc0(sizeof(module_t*) * __modreg->count);
    arraylist_foreach(__modreg, __load_module, sys);

    debug("successfully loaded %u of %u registered modules", __loaded_mod_count, __modreg->count);

    // the registry stays: modules are looked up by name and launched at run time
    return CODE_SUCCESS;
}

code_t start_registered_modules() {
    if (__started_mod_count < __loaded_mod_count && sys.modules[__started_mod_count] != NULL) {
        debug("starting module %s", debug_name_get(sys.modules[__started_mod_count]));
        code_t result = module_start(sys.modules[__started_mod_count]);
        if (result != CODE_SUCCESS) {
            error(result, "failed to start module %s with code: %i", debug_name_get(sys.modules[__started_mod_count]), result);
            return result;
        } else {
            __started_mod_count++;
            
            if (__started_mod_count < __loaded_mod_count) {
                return CODE_PARTIAL_SUCCESS;
            } else {
                debug("all modules started");
                return CODE_SUCCESS;
            }
        }
    } else {
        warn("all modules started but start_registered_modules still being called");
        return CODE_SUCCESS;
    }
}

code_t module_init(module_t *self, sys_t *sys, module_reg_t *reg) {
    return __module_init(self, sys, reg, NULL);
}

static code_t __module_init(module_t *self, sys_t *sys, module_reg_t *reg, const module_launch_t *opts) {
    code_t result = CODE_UNHANDLED;
    self->sys = sys;

    if (self->proc == NULL) {
        self->proc = reg->proc;

        if (self->proc == NULL) {
            // kept for the next launch, a module has one proc for its whole life
            self->proc = MALLOC0_FROM(__modreg->base.mem, sizeof(proc_t));
            validate_alloc(self->proc);
        }
    }

    proc_config_t cfg = PROC_CONFIG();
    cfg.name = debug_name_get(self);
    cfg.impl = self;
    cfg.priority = PRIORITY_DEFAULT;
    cfg.init = __module_proc_init;
    cfg.start = __module_proc_start;
    cfg.update = __module_proc_update;
    cfg.stop = __module_proc_stop;
    cfg.dispose = __module_proc_dispose;
    cfg.state = NULL;
    if (opts != NULL) {
        cfg.in = opts->in;
        cfg.out = opts->out;
        cfg.err = opts->err;
    }
    cfg.target_cpu_core_num = reg->requested_core;
    cfg.impl = self;

    if (!cfg.target_cpu_core_num.has_value) {
        cfg.target_cpu_core_num = NULLABLE(uint8, 0);
    }
    
    result = proc_init(self->proc, &cfg);
    if (FAILURE) {
        return error(result, "failed to initialize module %s proc with code: %i", debug_name_get(self), result);
    }

    // the proc is handed to the scheduler by the caller, after init has succeeded

    // before init, so that the module can read its arguments there
    if (opts != NULL && opts->argc > 0) {
        try_fail(proc_set_args(self->proc, opts->argc, opts->argv));
    }

    if (self->init != NULL) {
        debug("initializing module %x", self->id);
        result = self->init(self, reg);

        if (SUCCESS) {
            self->state = MOD_STATE_INITIALIZED;
        } else {
            self->state = MOD_STATE_ERROR;
            return error(result, "module %x failed to initialize with code: %i", self->id, result);
        }
    } else {
        warn("module %x has no init function", self->id);
        self->state = MOD_STATE_INITIALIZED;
    }

    return result;
}

code_t module_start(module_t *self) {
    validate(self != NULL);
    validate(self->state < MOD_STATE_IDLE);

    // force enable the module when it is started
    self->state = MOD_STATE_DISABLED;
    code_t result = module_enable(self, true);

    if (self->start != NULL) {
        debug("starting module %x", self->id);
        result = self->start(self);

        if (SUCCESS) {
            self->state = MOD_STATE_IDLE;
        }
    } else {
        warn("module %x has no start function", self->id);
        self->state = MOD_STATE_IDLE;
    }

    return result;
}

code_t module_update(module_t *self) {
    validate(self != NULL);

#if OS_CAPS(IO_CPU)
    if (self->proc->cpu_core != CPU_CORE_CURRENT) {
        return error(CODE_INVALID_STATE, "module %x is being updated on core%i but is assigned to core%i", self->id, CPU_CORE_CURRENT_NUM, self->proc->cpu_core->core_num);
    }
#endif

    if (self->state == MOD_STATE_IDLE) {
        if (self->update != NULL) {
#if OS_CAPS(SYS_PROC)
            // TODO: ensure the module's proc is the active proc on the core
            // really this should be handled elsewhere, either by the scheduler or kernel
            // but for now we will do it here to be sure until all other paths are
            // fleshed out
            // cpu_core_active_proc_set(self->proc->cpu_core, self->proc);
#endif
            self->state = MOD_STATE_RUNNING;
            code_t result = self->update(self);
            self->state = MOD_STATE_IDLE;
            return result;
        } else {
            warn("module %x has no update function", self->id);
        }
    }
    return CODE_UNHANDLED;
}

code_t module_pause(module_t *self) {
    validate(self != NULL);

    if (self->state == MOD_STATE_RUNNING || self->state == MOD_STATE_IDLE) {
        self->state = MOD_STATE_PAUSED;
        debug("paused module %x", self->id);
        return CODE_SUCCESS;
    }
    return CODE_UNHANDLED;
}

code_t module_resume(module_t *self) {
    validate(self != NULL);

    if (self->state == MOD_STATE_PAUSED) {
        self->state = MOD_STATE_IDLE;
        debug("resumed module %x", self->id);
        return CODE_SUCCESS;
    }
    return CODE_UNHANDLED;
}

code_t module_stop(module_t *self) {
    validate(self != NULL);

    code_t result = CODE_UNHANDLED;
    
    if (FAILURE) {
        return result;
    }
    
    if ((self->state == MOD_STATE_RUNNING) || (self->state == MOD_STATE_PAUSED)) {
        if (self->stop != NULL) {
            debug("stopping module %x", self->id);
            result = self->stop(self);

            if (SUCCESS) {
                self->state = MOD_STATE_HALTED;
            }
        } else {
            warn("module %x has no stop function", self->id);
        }
    } else {
        warn("module %x is not running", self->id);
    }

    return result;
}

code_t module_enable(module_t *self, bool enable) {
    code_t result = CODE_UNHANDLED;

    if (enable) {
        if (self->state == MOD_STATE_DISABLED) {
            if (self->enable != NULL) {
                debug("enabling module %x", self->id);
                result = self->enable(self, true);

                if (!FAILURE) {
                    self->state = MOD_STATE_IDLE;
                }
            } else {
                warn("module %x has no enable function", self->id);
                self->state = MOD_STATE_IDLE;
            }
        } else {
            warn("module %x is already enabled", self->id);
            result = CODE_NO_CHANGE;
        }
    } else {
        if (self->state != MOD_STATE_DISABLED) {
            if (self->enable != NULL) {
                debug("disabling module %x", self->id);
                result = self->enable(self, false);

                if (!FAILURE) {
                    self->state = MOD_STATE_DISABLED;
                }
            } else {
                warn("module %x has no disable function", self->id);
                self->state = MOD_STATE_DISABLED;
            }
        } else {
            warn("module %x is already disabled", self->id);
            result = CODE_NO_CHANGE;
        }
    }
    return result;
}


code_t module_dispose(module_t *self) {
    validate(self != NULL);

    if (self->dispose != NULL) {
        debug("disposing module %x", self->id);

        code_t result = self->dispose(self);
        
        if (!SUCCESS) {
            return error(result, "module %x failed to dispose with code: %i", self->id);
        } else {
            debug("module %x disposed", self->id);
            return CODE_SUCCESS;
        }
    } else {
        warn("module %x has no dispose function", self->id);
        return CODE_UNIMPLEMENTED;
    }
}

code_t module_get_comm_streams(module_t *self, stream_t **send, stream_t **recv) {
    validate(self != NULL);

    if (self->get_comm_streams != NULL) {
        code_t result = self->get_comm_streams(self, send, recv);

        if (!SUCCESS) {
            warn("module %x failed to get comm streams with code: %i", self->id, result);
            return result;
        } else {
            debug("module %x got comm streams", self->id);
            return CODE_SUCCESS;
        }
    } else {
        warn("module %x has no get_comm_streams function", self->id);
        return CODE_UNIMPLEMENTED;
    }
}

code_t module_sys_action(sys_t *sys, module_action_t action) {
    static int i = 0;
    static code_t result = CODE_UNHANDLED;
    len_t success_count = 0;

    // sys.modules has a slot per registry entry, see load_registered_modules
    for (i = 0; i < module_registered_count(); i++) {
        if (sys->modules[i] != NULL) {
            switch (action) {
                case MOD_ACTION_INIT:
                    return error(CODE_INVALID_ACTION, "MOD_ACTION_INIT should not be called from module_sys_action, use load_registered_modules instead");
                case MOD_ACTION_START:
                    result = module_start(sys->modules[i]);
                    break;
                case MOD_ACTION_PAUSE:
                    result = module_pause(sys->modules[i]);
                    break;
                case MOD_ACTION_RESUME:
                    result = module_resume(sys->modules[i]);
                    break;
                case MOD_ACTION_UPDATE:
                    result = module_update(sys->modules[i]);
                    break;
                case MOD_ACTION_STOP:
                    result = module_stop(sys->modules[i]);
                    break;
                default:
                    return error(CODE_INVALID_ACTION, "invalid module action: %i", action);
            }

            if (FAILURE) {
                error(result, "got non-success result from module %s action %i", debug_name_get(sys->modules[i]), action);
            } else {
                success_count++;
            }
        }
    }

    return success_count == __loaded_mod_count ? CODE_SUCCESS : (success_count > 0 ? CODE_PARTIAL_SUCCESS : CODE_ERROR);
}

void update_loaded_modules() {
    static int i = 0;
    static code_t result = CODE_UNHANDLED;
    
    // sys.modules has a slot per registry entry, see load_registered_modules
    for (i = 0; i < module_registered_count(); i++) {
        if (sys.modules[i] != NULL) {
            module_t *mod = sys.modules[i];
#if MEASURE_MODULE_UPDATE_TIME
            ticks_t start = hal_get_ticks();
#endif
            result = module_update(mod);
#if MEASURE_MODULE_UPDATE_TIME
            ticks_t end = hal_get_ticks();
#endif

            if (FAILURE) {
                warn("got non-success result from module_update: %s", debug_name_get(sys.modules[i]));
            }
#if MEASURE_MODULE_UPDATE_TIME
            if (end - start > 100000) {
                debug("module %s update took %i ticks", sys.modules[i]->debug_name, end - start);
            }
#endif
        }
    }
}



#endif