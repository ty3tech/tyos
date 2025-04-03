#include "t3/core.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/core/time.h"
#include "t3/sys/os.h"
#include "t3/io/cpu.h"
#include "t3/sys/modules.h"
#include "t3/sys/thread.h"
#include "t3/sys/actors.h"
#include "t3/io/irq.h"
#include "t3/containers/linklist.h"
#include "t3/containers/pool.h"


#if OS_CAPS(SYS_MAIN)





struct __sys sys;
proc_t main_proc;
#if OS_CAPS(SYS_THREAD)
thread_t *main_thread;
#endif
jmp_t ex_main;
static queue_t __event_queue;
static pool_t __event_pool;

static void __process_queued_events();


void os_switch_context(inst_num_t core_num) {
}

ticks_t get_ticks() {
    // override base get_ticks, which returns hal_get_ticks, with the ticks from the system clock
    // this ensures nothing gets ticks that are ahead of the current system clock which is updated
    // every frame
    return sys.clk.ticks;
}

#define FRAME_INIT_BOARD 2
#define FRAME_LOAD_MODULES 10
#define FRAME_START_MODULES 20
#define FRAME_START_NEXT_MODULE 10


#ifndef OS_LONG_FRAME_TICKS
#if CFG_SYS_SYSTICK_ENABLED
#define OS_LONG_FRAME_TICKS (CFG_SYS_UPDATE_INTERVAL_MS * 1000 * 1000 * 2)
#else
#define OS_LONG_FRAME_TICKS 500000
#endif
#endif

static void __os_begin_frame() {
    // TODO: decide if log indentation is still a useful feature and if it should be
    // allowed on the global scope like this?
    indent_to(0);
    stopwatch_update(&sys.clk);
    mem_update_frame(sys.frame);

    if (sys.clk.elapsed_ticks > OS_LONG_FRAME_TICKS) {
        warn("frame %llu took %llu ticks to complete", sys.clk.cur_frame, sys.clk.elapsed_ticks);
    }

    os_exec_timed_funcs(sys.clk.cur_frame);
    __process_queued_events();
}

static void __os_end_frame() {
#ifdef REPORT_FRAME_ALLOCS
    mem_update_frame(sys.clk.cur_frame);
#endif

#if OS_LOG_FRAMES
    if (def_log().log_counter > 0) {
        indent(-1);
        debug("[------------------ END FRAME %u ------------------]\r\n", sys.clk.cur_frame);

        def_log().log_counter = 0;
    }
#endif
}


static code_t __os_shutdown() {
    code_t result = CODE_UNHANDLED;
    sys.state = OS_STATE_STOPPING;

    // TODO: stop any threads, coroutines, etc.
    // if (main_thread != NULL) {
    //     thread_stop(main_thread);
    // }

    try(module_sys_action(&sys, MOD_ACTION_STOP));
    try(module_sys_action(&sys, MOD_ACTION_DISPOSE));
    
    if (main_proc.proc_dispose != NULL) {
        main_proc.proc_dispose(&main_proc);
    }

    // TODO: check all processors for dispose functions and call them

    result = try(hal_sys_deinit());
    
    sys.state = OS_STATE_STOPPED;

    return result;
}

static void __os_update() {
    if (sys.state == OS_STATE_PAUSED) {
        nop();
    } else if (sys.state == OS_STATE_SLEEPING) {
        sleep_ticks(100);
    } else {
        sys.frame++;

        if (sys.frame)
        
#if CFG_USR_THREADING_ENABLED
        if (thread_scheduler_update(thread_scheduler_current())) {
            port_switch_context();
        }
#endif
        __os_begin_frame();
#if CFG_SYS_SYSCOMM_ENABLED
        syscomm_update(&sys.comm);
#endif  

        try(hal_sys_update());
        update_loaded_modules();

        __os_end_frame();
    }
}

static code_t __sys_proc_exit(proc_t *proc) {
    // TODO: graceful shutdown/restart? do what?
    if (main_proc.proc_dispose != NULL) {
        return main_proc.proc_dispose(&main_proc);
    }
    return CODE_SUCCESS;
}

static code_t __sys_proc_update(proc_t *proc) {
    __os_update();
    return CODE_SUCCESS;
}

#if OS_CAPS(CORE_LOG)
__initializer__(sys,
    __initialize__(mem);
    __initialize__(logging);
)
#endif


typedef struct {
    void (*task)(void *args);
    priority_t priority;
    char *name;
    void *args;
} startup_task_t;

static linklist_t *__startup_tasks = NULL;
static int __startup_task_count = 0;

// TODO: are these in use anymore?
void add_startup_task(void(*task)(void *args), priority_t priority, char *name, void *args) {
    if (__startup_tasks == NULL) {
        __startup_tasks = alloc_std.alloc(sizeof(linklist_t));
        linklist_config_t args = LINKLIST_CONFIG();
        debug_name_set(&args, "startup_tasks");
        args.init_capacity = 8;
        args.mem = &alloc_std;
        linklist_init(__startup_tasks, &args);
        if (__startup_tasks == NULL) {
            fatal(CODE_ALLOC_FAIL, "failed to create startup tasks list");
            return;
        }
    }

    startup_task_t *task_entry = __startup_tasks->base.mem->alloc(sizeof(startup_task_t));
    if (task_entry == NULL) {
        raise_error_msg("failed to allocate memory for startup task");
        return;
    }

    task_entry->task = task;
    task_entry->priority = priority;
    task_entry->name = name;
    task_entry->args = args;

    linked_item_t *item = __startup_tasks->head;
    linked_item_t *prev = NULL;

    while (item != NULL && item->base.value != NULL) {
        if (task_entry->priority < ((startup_task_t *)item->base.value)->priority) {
            break;
        }
        prev = item;
        item = item->next;
    }

    if (prev == NULL) {
        linklist_insert_before(__startup_tasks, __startup_tasks->head, task_entry);
    } else {
        linklist_insert_after(__startup_tasks, prev, task_entry);
    }

    // debug("added startup task %i '%s' addr %p with priority %d", 
    //     __startup_task_count, task_entry->name, task, task_entry->priority);

    __startup_task_count++; 
}

static void __run_startup_tasks() {
    if (__startup_tasks != NULL) {
        int i = 0;
        linked_item_t *item = __startup_tasks->head;
        while (item != NULL) {
            startup_task_t *task = (startup_task_t *)item->base.value;
            if (task == NULL) {
                break;
            }
            debug("executing startup task %i '%s' addr %p with priority %d", 
                i, task->name, task->task, task->priority);
            task->task(task->args);
            item = item->next;
            __startup_tasks->base.mem->free(task);
            i++;
        }

        linklist_dispose(__startup_tasks);
        __startup_tasks = NULL;

        debug("startup tasks completed, executed %i", i);
    } else {
        debug("no startup tasks to run");
    }
}

static void __on_os_started() {
    sys.state = OS_STATE_RUNNING;
    info("os started");
}

static void __init_board_callback(timed_func_t *timer) {
    debug("initializing board");
    sys.board = &BOARD_LOCAL;
    board_t *result = board_create_local();

    if (result != sys.board) {
        fatal(CODE_UNHANDLED, "failed to create board");
    }
}

static void __load_modules_callback(timed_func_t *timer) {
    main_proc.retval = load_registered_modules(&sys);

    if (main_proc.retval != CODE_SUCCESS) {
        fatal(main_proc.retval, "failed to load modules");
    }
}

static void __start_modules_callback(timed_func_t *timer) {
    main_proc.retval = start_registered_modules();

    if (main_proc.retval == CODE_SUCCESS) {
        main_proc.retval = CODE_SUCCESS;
        timer->repeat_type = TIMED_REPEAT_NONE;
        __on_os_started();
    } else if (main_proc.retval == CODE_PARTIAL_SUCCESS) {
        timer->repeat_type = TIMED_REPEAT_REL_FRAME;
        timer->repeat = TIMED_ARGS_FRAME(FRAME_START_NEXT_MODULE);
    } else {
        fatal(main_proc.retval, "failed to start modules");
    }
}

code_t os_run() {
    __run_startup_tasks();
    
    // init memory tracking
    mem_update_frame(0);

    sys.state = OS_STATE_INITIALIZING;
#ifdef SYSENV
    sys.id = SYSENV;
#else
    sys.id = 0x0;
#endif

    main_proc.id = MAIN_PROC_ID;
    main_proc.impl = NULL;
    main_proc.proc_init = NULL;
    main_proc.proc_update = __sys_proc_update;
    main_proc.proc_dispose = __sys_proc_exit;
    main_proc.state = PROC_STATE_INIT;
    main_proc.retval = CODE_SUCCESS;

    hal_time_init();
    hal_sys_init();

#if CFG(THREADING_ENABLED)
    thread_schedulers_init();
    main_thread = thread_create(THREAD_PRIORITY_MIN, &main_proc, NULL);

    port_start_first_task();
#endif

    stopwatch_init(&sys.clk, TIME_PREC_S, true);
    
    queue_config_t queue_args = QUEUE_CONFIG();
    debug_name_set(&queue_args, "os_event_queue");
    queue_args.init_capacity = 16;
    // log_config_t queue_log_config = LOG_CONFIG();
    // queue_args.log_config = &queue_log_config;
    event_queue_init(&__event_queue, &queue_args);
    
    pool_config_t pool_args = TYPED_POOL_CONFIG(queued_event_t);
    // pool_args.item_type = (container_item_type_t){DATATYPE_OBJECT, sizeof(queued_event_t)};
    debug_name_set(&pool_args, "os_event_pool");
    pool_args.auto_expand = true;
    pool_args.init_capacity = 16;
    pool_args.item_init.prealloc = true;
    pool_args.preserve_returned_values = true;
    // pool_args.log_config = &queue_log_config;
    event_pool_init(&__event_pool, &pool_args);

    os_reg_func_frame(0, FRAME_INIT_BOARD, 0, PRIORITY_MAX, __init_board_callback, NULL);
    os_reg_func_frame(0, FRAME_LOAD_MODULES, 0, PRIORITY_MAX, __load_modules_callback, NULL);
    os_reg_func_frame(0, FRAME_START_MODULES, 0, PRIORITY_MAX, __start_modules_callback, NULL);
    
    // debug("initializing board");
    // sys.board = &BOARD_LOCAL;
    // board_create_local();

#if CFG(SYSCOMM_ENABLED)
    syscomm_init(&sys.comm);
#endif

    // main_proc.retval = load_registered_modules(&sys);

    // if (main_proc.retval == CODE_SUCCESS) {
    //     start_registered_modules();
    // }

    sys.state = OS_STATE_STARTING;

#if CFG(SYSTICK_ENABLED)
    debug("enabling systick update routine at %ims", CFG_SYS_UPDATE_INTERVAL_MS);
    hal_sys_tick_register(__os_update, to_ticks(CFG_SYS_UPDATE_INTERVAL_MS, TIME_PREC_MS));
#else
    while (sys.state < OS_STATE_STOP_REQUESTED) {
        __os_update();

#if CFG_SYS_UPDATE_INTERVAL_MS
        sleep_ms(CFG_SYS_UPDATE_INTERVAL_MS);
#endif
    }
#endif

    if (sys.state == OS_STATE_STOP_REQUESTED) {
        main_proc.retval = __os_shutdown();
    } else {
        // otherwise shutdown is already in progress
        // should we wait here for it to finish?
        // can it even be triggered externally?
    }

    return main_proc.retval;
}

code_t os_shutdown() {
    // TODO: graceful shutdown/restart? do what?
    // if we have more control over modules/procs/threads we can do more here
    // can wait here a fixed amount of time for everything to shutdown
    // and then start forcefully killing things?
    sys.state = OS_STATE_STOP_REQUESTED;
    info("os shutdown requested");
    return CODE_SUCCESS;
}


//======== ERROR HANDLING ========//
// __attribute__((weak)) code_t handle_code(code_t code) {
//     if (code != CODE_SUCCESS) {
//         // TODO: fatal error handling, break into debugger/loop, analyze stack and registers, etc.
//         error(code, "received non-success code: %i", code);
//         raise_error_msgf("receive non-success code: %i", code);
//     }
//     return code;
// }

// static int __catch(jmp_buf jmp) {
//     code_t r = setjmp(jmp);

//     if (r != CODE_SUCCESS) {
// #if ALLOW_EXCEPTIONS
//         fatal(r, "fatal exception caught: code=%i, process allowed to continue", r);
//         return r;
// #else
//         ticks_t start = get_ticks();
//         ticks_t now = start + 1001;
//         while (1) {
//             if (now - start > 1000) {
//                 fatal(r, "fatal exception caught: code=%i, process will not continue", r);
//                 start = now;
//             }
//             nop();
//             now = get_ticks();
//         }
// #endif
//     } else {
//         return r;
//     }
// }

// __attribute__((weak)) bool try(code_t code) {
//     return try_catch(&__catch, code);
// }

// __attribute__((weak)) bool try_catch(ex_handler_t catch, code_t code) {
//     if (catch(ex_main) == 0) {
//         if (code < CODE_SUCCESS) {
//             // TODO: fatal error handling, break into debugger/loop, analyze stack and registers, etc.
//             // error(code, "received non-success code: %i", code);
//             longjmp(ex_main, code);
//             return false;
//         } else if (code > CODE_SUCCESS) {
//             info("received non-failure code: %i", code);
//         }
//         return true;
//     } else {
//         return false;
//     }
// }




/********* QUEUED EVENTS *********/

code_t os_enqueue_event(event_t *event, void *sender, void *args, void *state, event_handler_t dispose_callback) {
    validate(event != NULL);

    queued_event_t *qe = event_pool_take(&__event_pool);
    if (qe == NULL) {
        return error(CODE_NULL_REF, "failed to find queued_event in pool");
    }

    qe->event = event;
    qe->sender = sender;
    qe->args = args;
    qe->state = state;
    qe->dispose_callback = dispose_callback;

    if_not_try(event_queue_enqueue(&__event_queue, qe)) {
        return error(_os_code, "failed to enqueue event");
    } 

    debug("enqueued_event %p with event %p", qe, event);
    return CODE_SUCCESS;
}

static void __exec_queued_event(queued_event_t *qe) {
    event_t *event = qe->event;
    void *sender = qe->sender;
    void *args = qe->args;
    void *state = qe->state;
    event_handler_t dispose_callback = qe->dispose_callback;

    qe->event = NULL;
    qe->sender = NULL;
    qe->args = NULL;
    qe->state = NULL;
    qe->dispose_callback = NULL;

    pool_return(&__event_pool, qe);

    if (event != NULL) {
        debug("emitting queued event %p with event %p", qe, event);
        event_emit(event, sender, args);
    } else {
        error(CODE_INVALID_STATE, "queued event %p has no event", qe);
    }

    if (dispose_callback != NULL) {
        dispose_callback(event, sender, args, state);
    }
}

static void __process_queued_events() {
    int max = __event_queue.count;
    int i = 0;
    queued_event_t *qe = NULL;

    do {
        qe = event_queue_dequeue(&__event_queue);
        if (qe != NULL) {
            __exec_queued_event(qe);
            i++;
        }
    } while (i < max && qe != NULL);
}



// //======== TIMED_FUNCS ========//

// // TODO: revisit these... still necessary? can use hw timers or irq's or anything else for this?
// // can we at least make them more efficient? maybe use a queue or pool or something?

// static idgen_t __timed_func_idgen = IDGEN_INIT;
// typedef void (*timed_func_handler_t)(void *state);

// // TODO: should we use a pool for these? seems like a good candidate
// // TODO: should we use a linklist for these? seems like a good candidate. i think it was
// // created before linklist existed
// // TODO: can we merge frame_func and timed_func? the answer is yes.
// // typedef struct __timed_func {
// //     id32_t id;
// //     void (*func)(void *state);
// //     ticks_t target_ticks;
// //     ticks_t repeat;
// //     void *state;
// //     struct __timed_func *next;
// // } timed_func_t;

// static timed_func_t *__timed_funcs = NULL;
// static timed_func_t *__exec_func = NULL;

// static void __place_timed_func(timed_func_t *func) {
//     timed_func_t *tf = __timed_funcs;
//     timed_func_t *prev = NULL;

//     while (tf != NULL) {
//         if (tf->trigger_type == TIMED_TRIGGER_TIME) {
//             tf->trigger.ticks
//         }
//         if (tf->target_ticks > func->target_ticks) {
//             break;
//         } else {
//             prev = tf;
//             tf = tf->next;
//         }
//     }

//     if (prev == NULL) {
//         __timed_funcs = func;
//     } else {
//         func->next = tf;
//         prev->next = func;
//     }
// }

// static timed_func_t *__find_timed_func(id32_t func_id) {
//     timed_func_t *tf = __timed_funcs;
//     timed_func_t *prev = NULL;

//     while (tf != NULL) {
//         if (tf->id == func_id) {
//             return tf;
//         } else {
//             prev = tf;
//             tf = tf->next;
//         }
//     }

//     return NULL;
// }

// static bool __remove_timed_func(id32_t func_id) {
//     timed_func_t *tf = __timed_funcs;
//     timed_func_t *prev = NULL;

//     while (tf != NULL) {
//         if (tf->id == func_id) {
//             if (prev == NULL) {
//                 __timed_funcs = tf->next;
//             } else {
//                 prev->next = tf->next;
//             }
//             return true;
//         } else {
//             prev = tf;
//             tf = tf->next;
//         }
//     }

//     return false;
// }

// len_t os_clear_timed_funcs() {
//     timed_func_t *func = __timed_funcs;
//     timed_func_t *next = NULL;
//     len_t count = 0;

//     while(func != NULL) {
//         next = func->next;
//         mem->free(func);
//         func = next;
//         count++;
//     }
//     __timed_funcs = NULL;

//     return count;
// }

// static id32_t __os_reg_timed_func(timed_func_t *tf) {
//     if (tf->id == ID32_INVALID) {
//         tf->id = idgen_next(&__timed_func_idgen);
//     }
//     tf->next = NULL;

//     __place_timed_func(tf);

//     return tf->id;
// }

// static id32_t __os_rereg_timed_func(id32_t id, timed_func_t *tf) {
//     if (id > 0) {
//         if (__exec_func == NULL || __exec_func->id != id) {
//             timed_func_t *existing = __find_timed_func(id);
//             if (existing != NULL) {
//                 if (existing != tf) {
//                     error(CODE_INVALID_STATE, "os_rereg_timed_func: timed_func with id %u already exists but is not the same instance (%p != %p)", id, existing, tf);
//                 }
//                 return id;
//             }
//         }
//     }
//     return __os_reg_timed_func(tf);
// }
// id32_t os_rereg_timed_func(id32_t id, ticks_t target_ticks, ticks_t repeat, void (*func)(void *state), void *state) {
//     if (id > 0) {
//         if (__exec_func == NULL || __exec_func->id != id) {
//             timed_func_t *tf = __find_timed_func(id);
//             if (tf != NULL) {
//                 return id;
//             }
//         }
//     }
//     return os_reg_timed_func(target_ticks, repeat, func, state);

//     // if (id == 0 || (__exec_func == NULL || __exec_func->id != id) || __find_timed_func(id) == NULL) {
//     //     return os_reg_timed_func(target_ticks, repeat, func, state);
//     // } else {
//     //     return id;
//     // }
// }

// id32_t os_reg_timed_func(ticks_t target_ticks, ticks_t repeat, void (*func)(void *state), void *state) {
//     timed_func_t *tf = mem->alloc(sizeof(timed_func_t));
//     if (tf == NULL) {
//         error(CODE_ALLOC_FAIL, "failed to allocate memory for timed_func");
//         return 0;
//     }
    
//     tf->id = idgen_next(&__timed_func_idgen);
//     tf->func = func;
//     tf->target_ticks = sys.clk.ticks + target_ticks;
//     tf->repeat = repeat;
//     tf->state = state;
//     tf->next = NULL;

//     return __os_reg_timed_func(tf);
// }

// code_t os_stop_timed_func(id32_t func_id) {
//     if (__exec_func != NULL && __exec_func->id == func_id) {
//         // TODO: maybe we want to allow this? add a flagged_for_removal field or something?
//         // especially for recurring funcs, seems like the place you would generally want to stop them
//         // is from within the callback itself
//         warn("cannot stop timed function %u while it is executing", func_id);
//         return CODE_INVALID_STATE;
//     }
    
//     timed_func_t *tf = __timed_funcs;

//     while (tf != NULL) {
//         if (tf->id == func_id) {
//             if (!__remove_timed_func(tf->id)) {
//                 warn("timed function with id %u not removed", tf->id);
//             }

//             // should we assume we want to free the memory here?
//             mem->try_free(tf);
//             return CODE_SUCCESS;
//         } else {
//             tf = tf->next;
//         }
//     }

//     return error(CODE_INVALID_ID, "timed function with id %u not found", func_id);
// }

// static void __exec_timed_funcs(frame_t frame) {
//     timed_func_t *prev = NULL;
//     timed_func_t *tf = __timed_funcs;

//     while (tf != NULL) {
//         if (tf->target_ticks > 0 && tf->target_ticks <= sys.clk.ticks) {
//             // debug("executing timed_func %u", tf->id);
//             __exec_func = tf;
//             tf = __exec_func->next;
//             timed_func_handler_t func = __exec_func->func;

//             if (func == NULL) {
//                 error(CODE_INVALID_STATE, "timed function %u has no function", tf->id);
//                 __exec_func = NULL;
//                 continue;
//             }
            
//             void *state = __exec_func->state;

//             if (__exec_func->repeat > 0) {
//                 __exec_func->target_ticks = sys.clk.ticks + __exec_func->repeat;

//                 __remove_timed_func(__exec_func->id);
//                 __place_timed_func(__exec_func);
//             } else {
//                 __remove_timed_func(__exec_func->id);

//                 // mem->free(__exec_func);
//             }

//             __exec_func = NULL;

//             func(state);
//         } else {
//             prev = tf;
//             tf = tf->next;

//             if (tf == prev) {
//                 error(CODE_INVALID_STATE, "timed function list has a circular reference, func_id=%u", tf->id);
//                 tf->next = NULL;
//                 break;
//             }
//         }
//     }
// }

// id32_t timed_func_register(timed_func_t *self) {
//     return __os_reg_timed_func(self);
// }

// id32_t timed_func_reregister(id32_t id, timed_func_t *self) {
//     return __os_rereg_timed_func(id, self);
// }

// code_t timed_func_stop(id32_t func_id) {
//     return os_stop_timed_func(func_id);
// }



// //======== FRAME_FUNCS ========//
// // TODO: can we merge frame_func and timed_func? the answer is yes.
// typedef struct __frame_func {
//     void (*func)(void *state);
//     frame_t target_frame;
//     void *state;
//     struct __frame_func *next;
// } frame_func_t;

// static frame_func_t *frame_funcs = NULL;

// static void __exec_frame_funcs(frame_t frame) {
//     frame_func_t *ff = frame_funcs;
//     frame_func_t *prev = NULL;

//     while (ff != NULL) {
//         if (ff->target_frame <= frame) {
//             debug("executing frame_func on frame=%llu, target=%llu", frame, ff->target_frame);
//             ff->func(ff->state);

//             if (prev == NULL) {
//                 frame_funcs = ff->next;
//             } else {
//                 prev->next = ff->next;
//             }

//             mem->free(ff);
//             ff = prev == NULL ? frame_funcs : prev->next;
//         } else {
//             prev = ff;
//             ff = ff->next;
//         }
//     }
// }

// code_t os_reg_frame_func(void (*func)(void *state), frame_t target_frame, void *state) {
//     if (target_frame < sys.clk.cur_frame) {
//         return error(CODE_INVALID_PARAM, "frame function registration failed: target frame %llu is in the past", target_frame);
//     } else if (target_frame == sys.clk.cur_frame) {
//         func(state);
//         return CODE_SUCCESS;
//     } else {
//         frame_func_t *new_ff = mem->alloc(sizeof(frame_func_t));
//         new_ff->func = func;
//         new_ff->target_frame = target_frame;
//         new_ff->state = state;
//         new_ff->next = NULL;

//         // ff is the func we should insert directly after. if null, we set the top level func
//         frame_func_t *ff = frame_funcs;
//         while (ff != NULL) {
//             if (ff->target_frame == target_frame) {
//                 frame_func_t *cur_frame_func = ff;
//                 while (cur_frame_func->next != NULL && cur_frame_func->next->target_frame == target_frame) {
//                     cur_frame_func = cur_frame_func->next;
//                 }
//                 ff = cur_frame_func;
//                 break;
//             } else if (ff->next == NULL || ff->next->target_frame > target_frame) {
//                 break;
//             } else {
//                 ff = ff->next;
//             }
//         }

//         debug("registered new frame func for target frame %llu", target_frame);
        
//         if (ff == NULL) {
//             frame_funcs = new_ff;
//         } else {
//             new_ff->next = ff->next;
//             ff->next = new_ff;
//         }

//         return CODE_SUCCESS;
//     }
// }

WEAK code_t hal_sys_translate_native_code(int native_code) {
    return native_code == 0 ? CODE_SUCCESS : CODE_ERROR;
}

WEAK int hal_sys_translate_os_code(code_t os_code) {
    return (int)os_code;
}

#endif
