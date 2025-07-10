#include "t3/sys/core.h"
#include "t3/math.h"
#include "t3/core/time.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/containers/arraylist.h"
#include "t3/containers/pool.h"
#include "t3/containers/sortlist.h"



#if OS_CAPS(CORE_TIME)

//======== TIMED_FUNCS ========//

#define __POSTPONE_SCORE 0xfffffff0

// TODO: revisit these... still necessary? can use hw timers or irq's or anything else for this?
// can we at least make them more efficient? maybe use a queue or pool or something?

static bool __timed_funcs_initialized = false;
static idgen_t __timed_func_idgen = IDGEN_INIT;

// TODO: should we use a pool for these? seems like a good candidate
// TODO: should we use a linklist for these? seems like a good candidate. i think it was
// created before linklist existed
// TODO: can we merge frame_func and timed_func? the answer is yes.
// typedef struct __timed_func {
//     id32_t id;
//     void (*func)(void *state);
//     ticks_t target_ticks;
//     ticks_t repeat;
//     void *state;
//     struct __timed_func *next;
// } timed_func_t;

static timed_func_t *__exec_func = NULL;
static pool_t __timed_func_pool;
static sortlist_t __timed_funcs;

static component_log_t __log;
#define __verbose(_msg, ...) component_verbose(&__log, __FILE__ "::" LINE_NUM_STR "[" STR(__ASSERT_FUNC) "]: " _msg OPT_VARGS(__VA_ARGS__))
#define __debug(...) component_debug(&__log, __VA_ARGS__)
#define __info(...) component_info(&__log, __VA_ARGS__)
#define __warn(...) component_warn(&__log, __VA_ARGS__)
#define __error(_code, ...) component_error(&__log, _code, __VA_ARGS__)
#define __fatal(_code, ...) component_fatal(&__log, _code, __VA_ARGS__)

static bool __timed_func_is_ready(timed_func_t *timer) {
    if (timer == NULL) {
        __error(CODE_NULL_REF, "__timed_func_is_ready: timer is NULL");
        return false;
    }
    if (timer->trigger_type == TIMED_TRIGGER_PREDICATE) {
        return timer->trigger.predicate(timer);
    } else if (timer->trigger_type == TIMED_TRIGGER_DELAY) {
        // TIMED_TRIGGER_DELAY should calculate the abs_frame when it is registered and change it's trigger type
        __error(CODE_INVALID_STATE, "__timed_func_is_ready: relative time trigger should not reach here");
    } else if (timer->trigger_type == TIMED_TRIGGER_REL_FRAME) {
        // TIMED_TRIGGER_REL_FRAME should calculate the abs_frame when it is registered and change it's trigger type
        __error(CODE_INVALID_STATE, "__timed_func_is_ready: relative frame trigger should not reach here");
    } else if (timer->trigger_type == TIMED_TRIGGER_ABS_FRAME) {
        return timer->trigger.frame <= sys.clk.frame;
    } else if (timer->trigger_type == TIMED_TRIGGER_PULSE) {
        return *((byte_t *)timer->trigger.pulse_addr) > 0;
    } else if (timer->trigger_type == TIMED_TRIGGER_TIME) {
        return sys.clk.ticks >= timer->trigger.ticks;
    } else {
        __error(CODE_INVALID_STATE, "timed_func_calc_score: invalid trigger type %u", timer->trigger_type);
        return false;
    }
}

static uint32_t __timed_func_calc_score(timed_func_t *timer) {
    if (timer->trigger_type == TIMED_TRIGGER_PREDICATE) {
        bool rdy = timer->trigger.predicate(timer);
        if (rdy) {
            return timer->priority;
        } else {
            return __POSTPONE_SCORE;
        }
    } else if (timer->trigger_type == TIMED_TRIGGER_DELAY) {
        return timer->trigger.ticks + timer->priority;
    } else if (timer->trigger_type == TIMED_TRIGGER_REL_FRAME) {
        // TIMED_TRIGGER_REL_FRAME should calculate the abs_frame when it is registered and change it's trigger type
        __error(CODE_INVALID_STATE, "timed_func_calc_score: relative frame trigger should not reach here");
    } else if (timer->trigger_type == TIMED_TRIGGER_ABS_FRAME) {
        long diff = timer->trigger.frame - sys.clk.frame;
        if (diff > 0) {
            return diff + timer->priority;
        } else {
            // if diff is negative, compensate for the timer's priority, or cancel it out completely
            if (-diff > timer->priority) {
                return 0;
            } else {
                return timer->priority + diff;
            }
        }
    } else if (timer->trigger_type == TIMED_TRIGGER_PULSE) {
        bool pulse_active = *((byte_t *)timer->trigger.pulse_addr);
        if (pulse_active) {
            return timer->priority;
        } else {
            return __POSTPONE_SCORE;
        }
    } else if (timer->trigger_type == TIMED_TRIGGER_TIME) {
        long diff = timer->trigger.ticks - sys.clk.ticks;
        if (diff > 0) {
            return diff + timer->priority;
        } else {
            // if diff is negative, compensate for the timer's priority, or cancel it out completely
            if (-diff > timer->priority) {
                return 0;
            } else {
                return timer->priority + diff;
            }
        }
    } else {
        __error(CODE_INVALID_STATE, "timed_func_calc_score: invalid trigger type %u", timer->trigger_type);
        return 0;
    }
}

static int __timed_func_compare(datatype_comparison_t *compare) {
    timed_func_t *func_a = compare->a;
    timed_func_t *func_b = compare->b;

    uint32_t a_score = __timed_func_calc_score(func_a);
    uint32_t b_score = __timed_func_calc_score(func_b);

    return a_score - b_score;
}

static code_t __place_timed_func(timed_func_t *func) {
    validate(func != NULL);
    validate(func->id != ID32_INVALID);
    validate(func->callback != NULL);

    // transform any relative frame or time triggers into absolute ones so that we don't have 
    // to keep track of when they were registered and can just use the current frame/ticks

    // TODO: this can be very confusing for users, if the register a relative delay trigger,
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

    return sortlist_add(&__timed_funcs, func);
}

static timed_func_t *__find_timed_func(id32_t func_id) {
    timed_func_t *tf = NULL;

    if (__exec_func != NULL && __exec_func->id == func_id) {
        return __exec_func;
    }

    for (int i = 0; i < __timed_funcs.count; i++) {
        if_try(sortlist_get_at(&__timed_funcs, i, (void **)&tf)) {
            if (tf->id == func_id) {
                return tf;
            }
        } else {
            __error(CODE_INVALID_STATE, "os_find_timed_func: failed to get timed_func at index %d", i);
        }
    }
    return NULL;
}

static code_t __remove_timed_func(id32_t func_id) {
    timed_func_t *tf = NULL;

    for (int i = 0; i < __timed_funcs.count; i++) {
        if_try(sortlist_get_at(&__timed_funcs, i, (void **)&tf)) {
            if (tf->id == func_id) {
                sortlist_remove_at(&__timed_funcs, i);
                return CODE_SUCCESS;
            }
        } else {
            return __error(CODE_INVALID_STATE, "os_find_timed_func: failed to get timed_func at index %d", i);
        }
    }

    return CODE_NOT_FOUND;
}

len_t os_clear_timed_funcs() {
    return sortlist_clear(&__timed_funcs);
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
        if (__exec_func == NULL || __exec_func->id != id) {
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


// TODO: OS level interrupt to stop a timed function in progress? sounds risky
code_t os_stop_timed_func(id32_t func_id) {
    if (__exec_func != NULL && __exec_func->id == func_id) {
        // TODO: maybe we want to allow this? add a flagged_for_removal field or something?
        // especially for recurring funcs, seems like the place you would generally want to stop them
        // is from within the callback itself
        __warn("cannot stop timed function %u while it is executing", func_id);
        return CODE_INVALID_STATE;
    }
    
    return __remove_timed_func(func_id);
}

static void __timed_func_dispose(timed_func_t *timer) {
    if (pool_try_return(&__timed_func_pool, timer)) {
        // only reset the time if it was allocated from the pool
        timed_func_reset(timer);
    }
}

code_t os_exec_timed_funcs(frame_t frame) {
    if (!__timed_funcs_initialized) return CODE_UNINITIALIZED;

    if (__exec_func != NULL) {
        return __error(CODE_INVALID_STATE, "timed function %u is already executing", __exec_func->id);
    }

    
    if (__timed_funcs.count == 0) {
        return CODE_SUCCESS;
    } else if (__timed_funcs.auto_sort) {
        // if the list is set to auto-sort, we need to disable it while we process
        // otherwise, we could end up with a circular list. the process routine expects items
        // that are re-registered to be at the end of the list, and if we auto-sort
        // they could end up anywhere
        // warn("os_exec_timed_funcs: timed_funcs list is set to auto-sort, this can cause problems. disabling while processing...");
        __timed_funcs.auto_sort = false;
    } else if (!__timed_funcs.is_sorted) {
        if_not_try(sortlist_sort(&__timed_funcs)) {
            return __error(CODE_INVALID_STATE, "failed to sort timed functions");
        }
    }
    
    bool auto_sort_revert = __timed_funcs.auto_sort;
    
    code_t result = CODE_SUCCESS;
    timed_func_t *prev = NULL;
    timed_func_t *tf = sortlist_peek_head(&__timed_funcs);
    timed_func_t *tail = sortlist_peek_tail(&__timed_funcs);

    if (tf == NULL) {
        return __error(CODE_NULL_REF, "timed_funcs head is NULL but count is %u", __timed_funcs.count);
    }

    while (tf != NULL && __timed_func_is_ready(tf)) {
        if (__exec_func != NULL) {
            return __error(CODE_INVALID_STATE, "timed function %u is already executing", __exec_func->id);
        }

        if (prev != NULL && tf == prev) {
            return __error(CODE_INVALID_STATE, "timed function list has a circular reference, func_id=%u", tf->id);
        }
        
        tf = sortlist_dequeue(&__timed_funcs);

        if (tf == NULL) {
            return __error(CODE_NULL_REF, "failed to dequeue timed function");
        }
        
        __exec_func = tf;
        timed_func_handler_t callback = __exec_func->callback;

        if (callback == NULL) {
            __error(CODE_INVALID_STATE, "timed function %u has no function", tf->id);
            __exec_func = NULL;
            continue;
        }

        __verbose("executing timed_func: %u", tf->id);
        
        callback(tf);

        if (__exec_func->repeat_type == TIMED_REPEAT_ONCE) {
            __exec_func->trigger_type = TIMED_TRIGGER_REL_FRAME;
            __exec_func->trigger.frame = sys.clk.frame + 1;
            __exec_func->repeat_type = TIMED_REPEAT_NONE;
            __exec_func->repeat.frame = 0;
        } else if (__exec_func->repeat_type == TIMED_REPEAT_REL_FRAME) {
            __exec_func->trigger_type = TIMED_TRIGGER_REL_FRAME;
            __exec_func->trigger.frame = __exec_func->repeat.frame;
        } else if (__exec_func->repeat_type == TIMED_REPEAT_ABS_FRAME) {
            __exec_func->trigger_type = TIMED_TRIGGER_ABS_FRAME;
            __exec_func->trigger.frame = __exec_func->repeat.frame;
        } else if (__exec_func->repeat_type == TIMED_REPEAT_PULSE) {
            __exec_func->trigger_type = TIMED_TRIGGER_PULSE;
            __exec_func->trigger.pulse_addr = __exec_func->repeat.pulse_addr;
        } else if (__exec_func->repeat_type == TIMED_REPEAT_TIME) {
            __exec_func->trigger_type = TIMED_TRIGGER_TIME;
            __exec_func->trigger.ticks = __exec_func->repeat.ticks;
        } else if (__exec_func->repeat_type == TIMED_REPEAT_DELAY) {
            __exec_func->trigger_type = TIMED_TRIGGER_DELAY;
            __exec_func->trigger.ticks = __exec_func->repeat.ticks;
        } else if (__exec_func->repeat_type == TIMED_REPEAT_COUNTDOWN) {
            if (__exec_func->repeat.count > 0) {
                __exec_func->repeat.count--;
                __exec_func->trigger_type = TIMED_TRIGGER_IMMEDIATE;
            }

            if (__exec_func->repeat.count == 0) {
                __exec_func->repeat_type = TIMED_REPEAT_NONE;
                __exec_func->trigger_type = TIMED_TRIGGER_NONE;
            }
        }

        tf = sortlist_peek_head(&__timed_funcs);

        // if __exec_func re-registered itself, and the list was empty, it could end up being at the head again
        // otherwise, if we see it again, it could indicate a circular reference
        if (tf == __exec_func && __exec_func->repeat_type == TIMED_REPEAT_NONE) {
            result = __error(CODE_INVALID_STATE, "timed function list has a circular reference, func_id=%u", tf->id);
            __exec_func = NULL;
            break;
        }
        
        prev = __exec_func;
        __exec_func = NULL;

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

    if (__exec_func != NULL) {
        result = __error(CODE_INVALID_STATE, "timed function %u is still executing after exiting loop", __exec_func->id);
    }

    __exec_func = NULL;
    __timed_funcs.auto_sort = auto_sort_revert;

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
            if (__exec_func != NULL && __exec_func == tf) {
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
    log_cfg.tag = "timed_func_pool";

    pool_config_t pool_cfg = POOL_CONFIG();
    debug_name_set(&pool_cfg, "timed_func_pool");
    pool_cfg.init_capacity = 4;
    pool_cfg.item_type.datatype = DATATYPE_OBJECT;
    pool_cfg.item_type.size_hint = sizeof(timed_func_t);
    pool_cfg.log_config = &log_cfg;
    pool_init(&__timed_func_pool, &pool_cfg);

    log_cfg.tag = "timed_funcs_list";
    sortlist_config_t list_cfg = SORTLIST_CONFIG();
    debug_name_set(&list_cfg, "timed_funcs_list");
    list_cfg.item_type.datatype = DATATYPE_OBJECT;
    list_cfg.item_type.size_hint = sizeof(timed_func_t);
    list_cfg.compare = __timed_func_compare;
    list_cfg.allow_duplicates = false;
    list_cfg.auto_sort = true;
    pool_cfg.log_config = &log_cfg;
    sortlist_init(&__timed_funcs, &list_cfg);

    component_log_init(&__log, &__timed_funcs, "timed_funcs", &log_cfg);
}

STARTUP_TASK(__init_timed_funcs, SET_PRIORITY(PRIORITY_MAX, -10), NULL);


#endif
