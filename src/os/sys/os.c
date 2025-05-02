#include "t3/core.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/core/time.h"
#include "t3/sys/os.h"
#include "t3/perf.h"
#include "t3/io/cpu.h"
#include "t3/sys/modules.h"
#include "t3/sys/thread.h"
#include "t3/sys/actors.h"
#include "t3/io/irq.h"
#include "t3/containers/linklist.h"
#include "t3/containers/sortlist.h"
#include "t3/containers/pool.h"


#if OS_CAPS(SYS_MAIN)


#define PROF_GROUP "OS_MAIN"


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
    PROF_BEGIN(os_begin_frame, PROF_GROUP);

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

    PROF_END();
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

#if CFG_USR_THREADING_ENABLED
        if (thread_scheduler_update(thread_scheduler_current())) {
            port_switch_context();
        }
#endif
        PROF_FUNC(__os_begin_frame, PROF_GROUP);
#if CFG_SYS_SYSCOMM_ENABLED
        syscomm_update(&sys.comm);
#endif  

        PROF_FUNC(hal_sys_update, PROF_GROUP);
        PROF_FUNC(update_loaded_modules, PROF_GROUP);
        PROF_FUNC(__os_end_frame, PROF_GROUP);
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

static bool __os_hal_initialized = false;
static code_t __os_hal_init() {
    if (__os_hal_initialized) return CODE_NO_CHANGE;
    __os_hal_initialized = true;

    init_mem();
    init_logging();
    hal_time_init();
    return hal_sys_init();
}


typedef struct {
    startup_task_handler_t task_handler;
    priority_t priority;
    char *name;
    void *args;
} startup_task_t;

static sortlist_t *__startup_tasks = NULL;
// static linklist_t *__startup_tasks = NULL;
static int __startup_task_count = 0;

static int __startup_task_compare(datatype_comparison_t *comparison) {
    startup_task_t *task_a = (startup_task_t *)comparison->a;
    startup_task_t *task_b = (startup_task_t *)comparison->b;

    return task_a->priority - task_b->priority;
}

// TODO: add a dependencies argument? or allow vargs to be dependencies?
void add_startup_task(startup_task_handler_t task_handler, priority_t priority, char *name, void *args) {
    if (__startup_tasks == NULL) {
        __os_hal_init();

        // __startup_tasks = alloc_std.alloc0(sizeof(sortlist_t));
        __startup_tasks = MALLOC(sizeof(sortlist_t));
        sortlist_config_t list_cfg = SORTLIST_CONFIG();
        debug_name_set(&list_cfg, "startup_tasks");
        list_cfg.init_capacity = 8;
        // list_cfg.mem = &alloc_std;
        list_cfg.sort_dir = SORT_DIR_ASCENDING;
        list_cfg.item_type.datatype = DATATYPE_OBJECT;
        list_cfg.item_type.size_hint = sizeof(startup_task_t);
        list_cfg.auto_sort = false;
        // allow_duplicates is true because some startup tasks may be added multiple times with different args
        list_cfg.allow_duplicates = true;
        list_cfg.compare = __startup_task_compare;

        log_config_t log_cfg = LOG_CONFIG();
        log_cfg.tag = "startup_tasks";
        list_cfg.log_config = &log_cfg;
        
        sortlist_init(__startup_tasks, &list_cfg);
        if (__startup_tasks == NULL) {
            fatal(CODE_ALLOC_FAIL, "failed to create startup tasks list");
            return;
        }
    }

    startup_task_t *task_entry = __startup_tasks->base.base.mem->alloc(sizeof(startup_task_t));
    if (task_entry == NULL) {
        fatal(CODE_ALLOC_FAIL, "failed to allocate memory for startup task");
        return;
    }

    task_entry->task_handler = task_handler;
    task_entry->priority = priority;
    task_entry->name = name;
    task_entry->args = args;

    if_not_try(sortlist_add(__startup_tasks, task_entry)) {
        __startup_tasks->base.base.mem->free(task_entry);
        fatal(CODE_ALLOC_FAIL, "failed to insert startup task into list");
        return;
    }

    __startup_task_count++; 
}

static void __run_startup_tasks() {
    if (__startup_tasks != NULL) {
        if_not_try(sortlist_sort(__startup_tasks)) {
            return;
        }

        int i = 0;
        iterator_t itr;
        __startup_tasks->base.base.get_iterator(&__startup_tasks->base.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_DIR_FORWARD);
        
        while (iterator_next(&itr)) {
            startup_task_t *task = (startup_task_t *)itr.current;
            if (task == NULL) {
                error(CODE_NULL_REF, "startup task is null");
                continue;
            } else if (task->task_handler == NULL) {
                error(CODE_NULL_REF, "startup task delegate is null");
                continue;
            }
            debug("executing startup task %i '%s' addr %p with priority %d", 
                __startup_task_count, task->name, task->task_handler, task->priority);
            task->task_handler(task->args);
            __startup_tasks->base.base.mem->free(task);
            __startup_task_count--;
            i++;
        }
        
        sortlist_dispose(__startup_tasks);
        __startup_tasks = NULL;

        debug("startup tasks completed, executed %i", i);
    } else {
        debug("no startup tasks to run");
    }
}

// void add_startup_task(void(*task)(void *args), priority_t priority, char *name, void *args) {
//     if (__startup_tasks == NULL) {
//         __startup_tasks = alloc_std.alloc0(sizeof(linklist_t));
//         // __startup_tasks = mem->alloc(sizeof(linklist_t));
//         linklist_config_t args = LINKLIST_CONFIG();
//         debug_name_set(&args, "startup_tasks");
//         args.init_capacity = 8;
//         args.mem = &alloc_std;
//         linklist_init(__startup_tasks, &args);
//         if (__startup_tasks == NULL) {
//             fatal(CODE_ALLOC_FAIL, "failed to create startup tasks list");
//             return;
//         }
//     }

//     startup_task_t *task_entry = __startup_tasks->base.mem->alloc(sizeof(startup_task_t));
//     if (task_entry == NULL) {
//         fatal(CODE_ALLOC_FAIL, "failed to allocate memory for startup task");
//         return;
//     }

//     task_entry->task = task;
//     task_entry->priority = priority;
//     task_entry->name = name;
//     task_entry->args = args;

//     linked_item_t *item = __startup_tasks->head;
//     linked_item_t *prev = NULL;

//     while (item != NULL && item->base.value != NULL) {
//         if (task_entry->priority < ((startup_task_t *)item->base.value)->priority) {
//             break;
//         }
//         prev = item;
//         item = item->next;
//     }

//     if (prev == NULL) {
//         item = linklist_insert_before(__startup_tasks, __startup_tasks->head, task_entry);
//     } else {
//         item = linklist_insert_after(__startup_tasks, prev, task_entry);
//     }

//     if (item == NULL) {
//         __startup_tasks->base.mem->free(task_entry);
//         fatal(CODE_ERROR, "failed to insert startup task into list");
//         return;
//     }

//     // debug("added startup task %i '%s' addr %p with priority %d", 
//     //     __startup_task_count, task_entry->name, task, task_entry->priority);

//     __startup_task_count++; 
// }

// static void __run_startup_tasks() {
//     if (__startup_tasks != NULL) {
//         int i = 0;
//         linked_item_t *item = __startup_tasks->head;
//         while (item != NULL) {
//             startup_task_t *task = (startup_task_t *)item->base.value;
//             if (task == NULL) {
//                 break;
//             }
//             debug("executing startup task %i '%s' addr %p with priority %d", 
//                 i, task->name, task->task, task->priority);
//             task->task(task->args);
//             item = item->next;
//             __startup_tasks->base.mem->free(task);
//             i++;
//         }

//         linklist_dispose(__startup_tasks);
//         __startup_tasks = NULL;

//         debug("startup tasks completed, executed %i", i);
//     } else {
//         debug("no startup tasks to run");
//     }
// }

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

    // os_reg_func_frame(0, FRAME_INIT_BOARD, 0, PRIORITY_MAX, __init_board_callback, NULL);
    // os_reg_func_frame(0, FRAME_LOAD_MODULES, 0, PRIORITY_MAX, __load_modules_callback, NULL);
    // os_reg_func_frame(0, FRAME_START_MODULES, 0, PRIORITY_MAX, __start_modules_callback, NULL);
    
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



/********* QUEUED EVENTS *********/
// TODO: move these somewhere else?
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

// TODO: can we tell the compiler to place transient functions like this in the heap so we can dispose of it after startup?
volatile static void __os_register_init_callbacks() {
    os_reg_func_frame(0, FRAME_INIT_BOARD, 0, PRIORITY_MAX, __init_board_callback, NULL);
    os_reg_func_frame(0, FRAME_LOAD_MODULES, 0, PRIORITY_MAX, __load_modules_callback, NULL);
    os_reg_func_frame(0, FRAME_START_MODULES, 0, PRIORITY_MAX, __start_modules_callback, NULL);
}

STARTUP_TASK(__os_register_init_callbacks, PRIORITY_MIN, NULL);



WEAK code_t hal_sys_translate_native_code(int native_code) {
    return native_code == 0 ? CODE_SUCCESS : CODE_ERROR;
}

WEAK int hal_sys_translate_os_code(code_t os_code) {
    return (int)os_code;
}

#endif
