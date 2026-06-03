#include "t3/sys/modules.h"
#include "t3/sys/os.h"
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
    debug("registering module");
    debug("registering module 0x%x", reg.module->id);
    debug("registering module %s", debug_name_get(reg.module));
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

static code_t __module_proc_dispose(proc_t *proc) {
    module_t *module = (module_t *)proc->impl;
    if (module == NULL) {
        return error(CODE_NULL_REF, "__module_proc_dispose: proc impl is NULL");
    }
    return module_dispose(module);
}

static void __load_module(void *value, index_t i, void *args) {
    sys_t *sys = args;
    module_reg_t *reg = (module_reg_t *)value;
    module_t *module = reg->module;
    module->sys = sys;

    code_t result = CODE_UNHANDLED;

    if (module->load == NULL) {
        error(CODE_UNIMPLEMENTED, "module %s has no load function", debug_name_get(module));
    } else {
        debug("loading module %s", debug_name_get(module));

        result = module->load();
    }

    if (FAILURE) {
        warn("failed to load module %s with code: %i", debug_name_get(module), result);
        sys->modules[i] = NULL;
    } else {
        if (reg->init_delay.has_value) {
            // TODO: delayed loading
        }

        // TODO: arraylist
        sys->modules[i] = module;
        
        if_try(module_init(module, sys, reg)) {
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
        } else {
            error(result, "failed to initialize module %s with code: %i", debug_name_get(module), result);
            sys->modules[i] = NULL;
        }
    }

    __modreg->base.mem->try_free(reg);
}

code_t load_registered_modules(sys_t *sys) {
    debug("loading registered modules");

    // TODO: wrap modules in a proc?
    
    if (__modreg == NULL || __modreg->count == 0) {
        return error(CODE_INVALID_STATE, "no modules registered");
    }

    if (__modreg->count != REGISTERED_MODULES_COUNT) {
        error(CODE_INVALID_STATE, "%u modules registered, expected %u", __modreg->count, REGISTERED_MODULES_COUNT);
    }
    
    sys->modules = mem->alloc(sizeof(module_t*) * __modreg->count);
    arraylist_foreach(__modreg, __load_module, sys);

    debug("successfully loaded %u modules", __loaded_mod_count);

    arraylist_dispose(__modreg);
    __modreg->base.mem->try_free(__modreg);
    __modreg = NULL;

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
    code_t result = CODE_UNHANDLED;
    self->sys = sys;

    if (self->proc == NULL) {
        self->proc = reg->proc;

        if (self->proc == NULL) {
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
    cfg.dispose = __module_proc_dispose;
    cfg.state = NULL;
    cfg.target_cpu_core_num = reg->requested_core;
    cfg.impl = self;

    if (!cfg.target_cpu_core_num.has_value) {
        cfg.target_cpu_core_num = NULLABLE(uint8, 0);
    }
    
    result = proc_init(self->proc, &cfg);
    if (FAILURE) {
        TRY_FREE_FROM(__modreg->base.mem, self->proc);
        return error(result, "failed to initialize module %s proc with code: %i", debug_name_get(self), result);
    }

    cpu_core_add_proc(self->proc->cpu_core, self->proc);

    if (self->init != NULL) {
        debug("initializing module %x", self->id);
        result = self->init(reg);

        if (SUCCESS) {
            self->state = MOD_STATE_INITIALIZED;
        } else {
            self->state = MOD_STATE_ERROR;
            return error(result, "module %x failed to initialize with code: %i", self->id, result);
        }
    } else {
        warn("module %x has no init function", self->id);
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
        result = self->start();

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
            cpu_core_active_proc_set(self->proc->cpu_core, self->proc);
#endif
            self->state = MOD_STATE_RUNNING;
            code_t result = self->update();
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
            result = self->stop();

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
                result = self->enable(true);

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
                result = self->enable(false);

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

        code_t result = self->dispose();
        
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
        code_t result = self->get_comm_streams(send, recv);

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

    for (i = 0; i < __loaded_mod_count; i++) {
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
    
    for (i = 0; i < __loaded_mod_count; i++) {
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