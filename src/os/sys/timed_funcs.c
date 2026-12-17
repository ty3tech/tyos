#include "t3/sys/core.h"
#include "t3/math.h"
#include "t3/core/time.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/containers/arraylist.h"
#include "t3/containers/pool.h"
#include "t3/containers/sortlist.h"



#if OS_CAPS(CORE_TIMED_FUNCS)

//======== TIMED_FUNCS ========//

#define __POSTPONE_SCORE 0xfffffff0

// TODO: revisit these... still necessary? can use hw timers or irq's or anything else for this?
// can we at least make them more efficient? maybe use a queue or pool or something?

static bool __timed_funcs_initialized = false;
static idgen_t __timed_func_idgen = IDGEN_INIT;

#if OS_CAPS(IO_CPU)
#define EXEC_FUNC CPU_CORE_CURRENT->exec_timed_func
#define TIMED_FUNCS CPU_CORE_CURRENT->timed_funcs
#else
static timed_func_t *EXEC_FUNC = NULL;
static sortlist_t TIMED_FUNCS;
#endif
static pool_t __timed_func_pool;

static component_log_t __log;
#define __verbose(_msg, ...) component_verbose(&__log, __FILE__ "::" LINE_NUM_STR "[%s]: " _msg, __ASSERT_FUNC OPT_VARGS(__VA_ARGS__))
#define __debug(...) component_debug(&__log, __VA_ARGS__)
#define __info(...) component_info(&__log, __VA_ARGS__)
#define __warn(...) component_warn(&__log, __VA_ARGS__)
#define __error(_code, ...) component_error(&__log, _code, __VA_ARGS__)
#define __fatal(_code, ...) component_fatal(&__log, _code, __VA_ARGS__)

static code_t __place_timed_func(timed_func_t *func) {
    validate(func != NULL);
    validate(func->id != ID32_INVALID);
    validate(func->callback != NULL);

    // transform any relative frame or time triggers into absolute ones so that we don't have 
    // to keep track of when they were registered and can just use the current frame/ticks

    // TODO: this can be very confusing for users, if they register a relative delay trigger,
    // and attempt to re-use it later, it will be converted to an absolute trigger
    // and will either trigger immediately or not at all, depending on the current time
    // we really should find a better way to handle this
    if (func->trigger_type == TIMED_TRIGGER_REL_FRAME) {
        func->trigger.frame = sys.clk.frame + func->trigger.frame;
        func->trigger_type = TIMED_TRIGGER_ABS_FRAME;
    } else if (func->trigger_type == TIMED_TRIGGER_DELAY) {
        func->trigger.ticks = sys.clk.ticks + func->trigger.ticks;
        func->trigger_type = TIMED_TRIGGER_TIME;
    }

    return sortlist_add(&TIMED_FUNCS, func);
}

static timed_func_t *__find_timed_func(id32_t func_id) {
    timed_func_t *tf = NULL;

    if (EXEC_FUNC != NULL && EXEC_FUNC->id == func_id) {
        return EXEC_FUNC;
    }

    for (int i = 0; i < TIMED_FUNCS.count; i++) {
        if_try(sortlist_get_at(&TIMED_FUNCS, i, (void **)&tf)) {
            if (tf->id == func_id) {
                return tf;
            }
        } else {
            __error(CODE_INVALID_STATE, "os_find_timed_func: failed to get timed_func at index %d", i);
        }
    }
    return NULL;
}

static code_t __remove_timed_func(id32_t func_id, timed_func_t **out_timer) {
    timed_func_t *tf = NULL;

    for (int i = 0; i < TIMED_FUNCS.count; i++) {
        if_try(sortlist_get_at(&TIMED_FUNCS, i, (void **)&tf)) {
            if (tf->id == func_id) {
                sortlist_remove_at(&TIMED_FUNCS, i);
                if (out_timer != NULL) {
                    *out_timer = tf;
                }
                return CODE_SUCCESS;
            }
        } else {
            return __error(CODE_INVALID_STATE, "os_find_timed_func: failed to get timed_func at index %d", i);
        }
    }

    return CODE_NOT_FOUND;
}

len_t os_clear_timed_funcs() {
    return sortlist_clear(&TIMED_FUNCS);
}

static id32_t __os_reg_timed_func(timed_func_t *tf) {
    if (tf->id == ID32_INVALID) {
        tf->id = idgen_next(&__timed_func_idgen);
    } else {
        timed_func_t *existing = __find_timed_func(tf->id);
        if (existing != NULL) {
            if (existing != tf) {
                __error(CODE_INVALID_STATE, "os_reg_timed_func: timed_func with id %u already exists but is not the same instance (%p != %p)", tf->id, existing, tf);
            }
            return tf->id;
        }
    }

    __place_timed_func(tf);

    return tf->id;
}

static id32_t __os_rereg_timed_func(id32_t id, timed_func_t *tf) {
    if (id > 0) {
        if (EXEC_FUNC == NULL || EXEC_FUNC->id != id) {
            timed_func_t *existing = __find_timed_func(id);
            if (existing != NULL) {
                if (existing != tf) {
                    __error(CODE_INVALID_STATE, "os_rereg_timed_func: timed_func with id %u already exists but is not the same instance (%p != %p)", id, existing, tf);
                }
                return id;
            }
        } else {
            __warn("os_rereg_timed_func: timed_func with id %u is currently executing", id);
        }
    }
    return __os_reg_timed_func(tf);
}

static void __timed_func_dispose(timed_func_t *timer) {
    if (timer == NULL) return;
    
    if (pool_try_return(&__timed_func_pool, timer)) {
        // only reset the time if it was allocated from the pool
        timed_func_reset(timer);
    }
}

// TODO: OS level interrupt to stop a timed function in progress? sounds risky
code_t os_stop_timed_func(id32_t func_id) {
    if (EXEC_FUNC != NULL && EXEC_FUNC->id == func_id) {
        // TODO: maybe we want to allow this? add a flagged_for_removal field or something?
        // especially for recurring funcs, seems like the place you would generally want to stop them
        // is from within the callback itself
        __warn("cannot stop timed function %u while it is executing", func_id);
        return CODE_INVALID_STATE;
    }
    
    timed_func_t *timer = NULL;
    code_t result = __remove_timed_func(func_id, &timer);

    if (timer != NULL) {
        __timed_func_dispose(timer);
    } else if (result == CODE_NOT_FOUND) {
        __warn("timed function %u not found", func_id);
    } else if (FAILURE) {
        __error(result, "failed to remove timed function %u", func_id);
    }

    return result;
}

code_t os_exec_timed_funcs(frame_t frame) {
    if (!__timed_funcs_initialized) return CODE_UNINITIALIZED;

    if (EXEC_FUNC != NULL) {
        return __error(CODE_INVALID_STATE, "timed function %u is already executing", EXEC_FUNC->id);
    }

    
    if (TIMED_FUNCS.count == 0) {
        return CODE_SUCCESS;
    } else if (TIMED_FUNCS.auto_sort) {
        // if the list is set to auto-sort, we need to disable it while we process
        // otherwise, we could end up with a circular list. the process routine expects items
        // that are re-registered to be at the end of the list, and if we auto-sort
        // they could end up anywhere
        // warn("os_exec_timed_funcs: timed_funcs list is set to auto-sort, this can cause problems. disabling while processing...");
        TIMED_FUNCS.auto_sort = false;
    } else if (!TIMED_FUNCS.is_sorted) {
        if_not_try(sortlist_sort(&TIMED_FUNCS)) {
            return __error(CODE_INVALID_STATE, "failed to sort timed functions");
        }
    }
    
    bool auto_sort_revert = TIMED_FUNCS.auto_sort;
    
    code_t result = CODE_SUCCESS;
    timed_func_t *prev = NULL;
    timed_func_t *tf = sortlist_peek_head(&TIMED_FUNCS);
    timed_func_t *tail = sortlist_peek_tail(&TIMED_FUNCS);

    if (tf == NULL) {
        return __error(CODE_NULL_REF, "timed_funcs head is NULL but count is %u", TIMED_FUNCS.count);
    }

    while (tf != NULL && timed_func_is_ready(tf)) {
        if (EXEC_FUNC != NULL) {
            return __error(CODE_INVALID_STATE, "timed function %u is already executing", EXEC_FUNC->id);
        }

        if (prev != NULL && tf == prev) {
            return __error(CODE_INVALID_STATE, "timed function list has a circular reference, func_id=%u", tf->id);
        }
        
        tf = sortlist_dequeue(&TIMED_FUNCS);

        if (tf == NULL) {
            return __error(CODE_NULL_REF, "failed to dequeue timed function");
        }
        
        EXEC_FUNC = tf;
        timed_func_handler_t callback = EXEC_FUNC->callback;

        if (callback == NULL) {
            __error(CODE_INVALID_STATE, "timed function %u has no function", tf->id);
            EXEC_FUNC = NULL;
            continue;
        }

        __verbose("executing timed_func: %u", tf->id);
        
        callback(tf);

        if (EXEC_FUNC->repeat_type == TIMED_REPEAT_ONCE) {
            EXEC_FUNC->trigger_type = TIMED_TRIGGER_REL_FRAME;
            EXEC_FUNC->trigger.frame = sys.clk.frame + 1;
            EXEC_FUNC->repeat_type = TIMED_REPEAT_NONE;
            EXEC_FUNC->repeat.frame = 0;
        } else if (EXEC_FUNC->repeat_type == TIMED_REPEAT_REL_FRAME) {
            EXEC_FUNC->trigger_type = TIMED_TRIGGER_REL_FRAME;
            EXEC_FUNC->trigger.frame = EXEC_FUNC->repeat.frame;
        } else if (EXEC_FUNC->repeat_type == TIMED_REPEAT_ABS_FRAME) {
            EXEC_FUNC->trigger_type = TIMED_TRIGGER_ABS_FRAME;
            EXEC_FUNC->trigger.frame = EXEC_FUNC->repeat.frame;
        } else if (EXEC_FUNC->repeat_type == TIMED_REPEAT_PULSE) {
            EXEC_FUNC->trigger_type = TIMED_TRIGGER_PULSE;
            EXEC_FUNC->trigger.pulse_addr = EXEC_FUNC->repeat.pulse_addr;
        } else if (EXEC_FUNC->repeat_type == TIMED_REPEAT_TIME) {
            EXEC_FUNC->trigger_type = TIMED_TRIGGER_TIME;
            EXEC_FUNC->trigger.ticks = EXEC_FUNC->repeat.ticks;
        } else if (EXEC_FUNC->repeat_type == TIMED_REPEAT_DELAY) {
            EXEC_FUNC->trigger_type = TIMED_TRIGGER_DELAY;
            EXEC_FUNC->trigger.ticks = EXEC_FUNC->repeat.ticks;
        } else if (EXEC_FUNC->repeat_type == TIMED_REPEAT_COUNTDOWN) {
            if (EXEC_FUNC->repeat.count > 0) {
                EXEC_FUNC->repeat.count--;
                EXEC_FUNC->trigger_type = TIMED_TRIGGER_IMMEDIATE;
            }

            if (EXEC_FUNC->repeat.count == 0) {
                EXEC_FUNC->repeat_type = TIMED_REPEAT_NONE;
                EXEC_FUNC->trigger_type = TIMED_TRIGGER_NONE;
            }
        }

        tf = sortlist_peek_head(&TIMED_FUNCS);

        // if __exec_func re-registered itself, and the list was empty, it could end up being at the head again
        // otherwise, if we see it again, it could indicate a circular reference
        if (tf == EXEC_FUNC && EXEC_FUNC->repeat_type == TIMED_REPEAT_NONE) {
            result = __error(CODE_INVALID_STATE, "timed function list has a circular reference, func_id=%u", tf->id);
            EXEC_FUNC = NULL;
            break;
        }
        
        prev = EXEC_FUNC;
        EXEC_FUNC = NULL;

        if (prev->repeat_type == TIMED_REPEAT_NONE) {
            __timed_func_dispose(prev);
        } else {
            // TODO: need to be careful here, if the timed func is placed back in the list, 
            // it could end up being ready and triggered again creating an infinite loop possibility
            os_rereg_timed_func(prev->id, prev);
        }

        if (prev == tail) {
            // if we are at the end of the list that we started with, break out before we start repeating
            break;
        }
    }

    if (EXEC_FUNC != NULL) {
        result = __error(CODE_INVALID_STATE, "timed function %u is still executing after exiting loop", EXEC_FUNC->id);
    }

    EXEC_FUNC = NULL;
    TIMED_FUNCS.auto_sort = auto_sort_revert;

    return result;
}

id32_t os_reg_timed_func(timed_func_t *timer) {
    return __os_reg_timed_func(timer);
}

id32_t os_rereg_timed_func(id32_t id, timed_func_t *self) {
    return __os_rereg_timed_func(id, self);
}

id32_t os_timed_func(id32_t existing_id_or_zero, timed_trigger_type_t trigger_type, timed_args_t trigger_arg, 
    timed_repeat_type_t repeat_type, timed_args_t repeat_args, priority_t priority, 
    void (*callback)(timed_func_t *timer), void *state) {
    if (!__timed_funcs_initialized) {
        __error(CODE_UNINITIALIZED, "os_timed_func: timed functions not initialized");
        return ID32_INVALID;
    }
    
    if (existing_id_or_zero != ID32_INVALID) {
        timed_func_t *tf = __find_timed_func(existing_id_or_zero);

        if (tf != NULL) {
            if (EXEC_FUNC != NULL && EXEC_FUNC == tf) {
                __warn("os_timed_func: timed function %u is already executing", tf->id);
                return tf->id;
            }

            tf->trigger_type = trigger_type;
            tf->repeat_type = repeat_type;
            tf->trigger = trigger_arg;
            tf->repeat = repeat_args;
            tf->callback = callback;
            tf->state = state;
            tf->priority = priority;

            if_try(__place_timed_func(tf)) {
                return tf->id;
            } else {
                __error(CODE_INVALID_STATE, "os_timed_func: failed to place timed function %u", tf->id);
                return ID32_INVALID;
            }
        }
    } else {
        timed_func_t *tf = pool_take(&__timed_func_pool);
        if (tf == NULL) {
            __error(CODE_ALLOC_FAIL, "os_timed_func: failed to allocate memory for timed function");
            return ID32_INVALID;
        }

        tf->id = ID32_INVALID;
        tf->trigger_type = trigger_type;
        tf->repeat_type = repeat_type;
        tf->trigger = trigger_arg;
        tf->repeat = repeat_args;
        tf->callback = callback;
        tf->state = state;
        tf->priority = priority;

        return __os_reg_timed_func(tf);
    }
}

id32_t os_reg_func_delay(id32_t existing_id_or_zero, ticks_t delay_ticks, ticks_t repeat_interval, 
    priority_t priority, void (*callback)(timed_func_t *timer), void *state) {
    return os_timed_func(existing_id_or_zero, 
        TIMED_TRIGGER_DELAY, TIMED_ARGS_TICKS(delay_ticks),
        repeat_interval > 0 ? TIMED_REPEAT_DELAY : TIMED_REPEAT_NONE, 
        TIMED_ARGS_TICKS(repeat_interval), priority, callback, state);
}

id32_t os_reg_func_frame(id32_t existing_id_or_zero, frame_t target_frame, frame_t repeat_frames, 
    priority_t priority, void (*callback)(timed_func_t *timer), void *state) {
    return os_timed_func(existing_id_or_zero, 
        TIMED_TRIGGER_ABS_FRAME, TIMED_ARGS_FRAME(target_frame),
        repeat_frames > 0 ? TIMED_REPEAT_ABS_FRAME : TIMED_REPEAT_NONE, 
        TIMED_ARGS_FRAME(repeat_frames), priority, callback, state);
}




/******** TIMED_FUNC DEFAULT HANDLERS *********/
id32_t timed_func_register(timed_func_t *self) {
    return os_reg_timed_func(self);
}

id32_t timed_func_reregister(id32_t id, timed_func_t *self) {
    return __os_rereg_timed_func(id, self);
}

code_t timed_func_stop(id32_t func_id) {
    return os_stop_timed_func(func_id);
}


static void __init_timed_funcs(void *args) {
    if (__timed_funcs_initialized) return;
    __timed_funcs_initialized = true;

    log_config_t log_cfg = LOG_CONFIG();
    // TODO: need more configurable logging options
    log_cfg.threshold = CFG(LOGGING_SYS_TIMED_FUNCS);
    component_log_init(&__log, NULL, "timed_funcs", &log_cfg);
    
    log_cfg.tag = "timed_func_pool";

    pool_config_t pool_cfg = POOL_CONFIG();
    debug_name_set(&pool_cfg, "timed_func_pool");
    pool_cfg.init_capacity = 4;
    pool_cfg.item_type.datatype = DATATYPE_OBJECT;
    pool_cfg.item_type.size_hint = sizeof(timed_func_t);
    pool_cfg.log_config = &log_cfg;
    pool_init(&__timed_func_pool, &pool_cfg);

#if !OS_CAPS(IO_CPU)
    log_cfg.tag = "timed_funcs_list";

    sortlist_config_t list_cfg = SORTLIST_CONFIG();
    debug_name_set(&list_cfg, "timed_funcs_list");
    list_cfg.item_type.datatype = DATATYPE_OBJECT;
    list_cfg.item_type.size_hint = sizeof(timed_func_t);
    list_cfg.compare = timed_func_compare;
    list_cfg.allow_duplicates = false;
    list_cfg.auto_sort = true;
    list_cfg.log_config = &log_cfg;
    sortlist_init(&TIMED_FUNCS, &list_cfg);
#endif
}

STARTUP_TASK(__init_timed_funcs, SET_PRIORITY(PRIORITY_MAX, -9), NULL);


#endif
