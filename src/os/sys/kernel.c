#include "t3/core.h"
#include "t3/core/mem.h"
#include "t3/core/log.h"
#include "t3/core/time.h"
#include "t3/core/atomic.h"
#include "t3/sys/os.h"
#include "t3/hal/sys.h"
#include "t3/perf.h"
#include "t3/io/cpu.h"
#include "t3/sys/modules.h"
#include "t3/sys/thread.h"
#include "t3/sys/actors.h"
#include "t3/io/irq.h"
#include "t3/containers/linklist.h"
#include "t3/containers/sortlist.h"
#include "t3/containers/pool.h"
#include "t3/sys/scheduler.h"
#include "t3/sys/context.h"


#if OS_CAPS(SYS_KERNEL)


#define PROF_GROUP "SYS_KERNEL"
#define OS_SCHEDULER_COUNT (BOARD_CPU_COUNT * BOARD_CPU_CORE_COUNT)

struct __sys sys;
code_t *retval;
#if OS_CAPS(SYS_THREAD)
thread_t *main_thread;
#endif
jmp_t ex_main;
static bool __kernel_loaded = false;

#if OS_CAPS(CORE_EVENTS)
#if !OS_CAPS(SYS_SCHEDULER)
static queue_t __event_queue;
static pool_t __event_pool;
static event_coordinator_t __event_coord;
static code_t __os_enqueue_event(event_args_t *eargs, event_handler_t dispose_callback);
static void __process_queued_events();
#endif
#endif

#if OS_CAPS(SYS_SCHEDULER)
static sys_scheduler_t __schedulers[SYS_SCHEDULER_COUNT];
#else
#ifdef EVENT_COORDINATOR
#undef EVENT_COORDINATOR 
#endif
#define EVENT_COORDINATOR (&__event_coord)
#endif


static code_t __os_shutdown();
static int __proc_priority_compare(datatype_comparison_t *comparison);

void os_switch_context(inst_num_t core_num) {
}

ticks_t get_ticks() {
    // override base get_ticks, which returns hal_get_ticks, with the ticks from the system clock
    // this ensures nothing gets ticks that are ahead of the current system clock which is updated
    // every frame
    return sys.clk.ticks;
}

frame_t get_frame() {
    return sys.clk.frame;
}

// #define FRAME_INIT_BOARD 2
#define FRAME_LOAD_MODULES 10
#if OS_CAPS(SYS_SCHEDULER)
#define FRAME_KERNEL_LOADED 20
static void __kernel_loaded_callback(timed_func_t *timer) {
    __kernel_loaded = true;
}
#else
#define FRAME_START_MODULES 20
#define FRAME_START_NEXT_MODULE 10
static void __start_modules_callback(timed_func_t *timer);
#endif

#ifndef OS_LONG_FRAME_TICKS
#if CFG_SYS_SYSTICK_ENABLED
#define OS_LONG_FRAME_TICKS CFG_SYS_SYSTICK_ENABLED ? (CFG_SYS_SYSTICK_HZ * 1000 * 1000 * 2) : 500000
#else
#define OS_LONG_FRAME_TICKS 500000
#endif
#endif

// static void __init_board_callback(timed_func_t *timer);
static void __load_modules_callback(timed_func_t *timer);
static void __run_startup_tasks();

// TODO: can we tell the compiler to place transient functions like this in the heap so we can dispose of it after startup?
static void __os_register_init_callbacks(void *args) {
    // os_reg_func_frame(0, FRAME_INIT_BOARD, 0, PRIORITY_MAX, __init_board_callback, NULL);
    os_reg_func_frame(0, FRAME_LOAD_MODULES, 0, PRIORITY_MAX, __load_modules_callback, NULL);
#if OS_CAPS(SYS_SCHEDULER)
    os_reg_func_frame(0, FRAME_KERNEL_LOADED, 0, PRIORITY_MAX, __kernel_loaded_callback, NULL);
#else
    os_reg_func_frame(0, FRAME_START_MODULES, 0, PRIORITY_MAX, __start_modules_callback, NULL);
#endif
}

STARTUP_TASK(__os_register_init_callbacks, PRIORITY_MIN, NULL);


static void __os_begin_frame() {
    PROF_BEGIN(os_begin_frame, PROF_GROUP);

    // TODO: decide if log indentation is still a useful feature and if it should be
    // allowed on the global scope like this?
    indent_to(0);
    stopwatch_update(&sys.clk);
    mem_update_frame(sys.clk.frame);

#if CFG_SYS_MEASURE_OS_FRAMES
    if (sys.clk.elapsed_ticks > CFG_SYS_LONG_FRAME_TICKS) {
        warn("frame %llu took %llu ticks to complete", sys.clk.cur_frame, sys.clk.elapsed_ticks);
    }
#endif

#if !OS_CAPS(SYS_SCHEDULER)
    os_exec_timed_funcs(sys.clk.frame);
    __event_coord.process_queued_events();
#endif
    // __process_queued_events();

    PROF_END();
}


static void __os_end_frame() {
#ifdef REPORT_FRAME_ALLOCS
    mem_update_frame(sys.clk.frame);
#endif

#if OS_LOG_FRAMES
    if (def_log().log_counter > 0) {
        indent(-1);
        debug("[------------------ END FRAME %u ------------------]\r\n", sys.clk.cur_frame);

        def_log().log_counter = 0;
    }
#endif
}

#if OS_CAPS(SYS_SCHEDULER)
static code_t __os_begin_frame_handler(sys_scheduler_t *self) {
    __os_begin_frame();
    return CODE_SUCCESS;
}

static code_t __os_end_frame_handler(sys_scheduler_t *self) {
    __os_end_frame();
    return CODE_SUCCESS;
}
#endif

WEAK code_t hal_sys_update(inst_num_t core_num) {
    return CODE_SUCCESS;
}

#if !OS_CAPS(SYS_SCHEDULER)
static void __os_update() {
    sys.state = OS_STATE_UPDATING;

    if (sys.state == OS_STATE_PAUSED) {
        nop();
    } else if (sys.state == OS_STATE_SLEEPING) {
        sleep_ticks(100);
    } else {
        sys.clk.frame++;

#if CFG_USR_THREADING_ENABLED
        if (thread_scheduler_update(thread_scheduler_current())) {
            port_switch_context();
        }
#endif

        __os_begin_frame();
        
#if CFG_SYS_SYSCOMM_ENABLED
        syscomm_update(&sys.comm);
#endif  

        hal_sys_update(0);
        cpu_core_t *current_core = CPU_CORE_CURRENT;
        if (current_core == NULL) {
            error(CODE_NULL_REF, "os_update: current cpu core is NULL");
            return;
        }
#if OS_CAPS(SYS_PROC)
        if (current_core->active_proc != NULL) {
            if (current_core->active_proc->status == PROC_STATUS_INIT) {
                // proc has not yet been initialized, which indicates something went wrong...
                // try again to initialize it and if that fails, dispose of it and raise an error
            }

            if (current_core->active_proc->status == PROC_STATUS_YIELDING) {
                // the active proc has yielded, so we need to save it's context and switch to another proc
                
            } else if (current_core->active_proc->status == PROC_STATUS_RESUMING) {
                // we are resuming a yielding proc, so restore it's context

            }
            if (current_core->active_proc->status == PROC_STATUS_RUNNING) {
                proc_t *proc = PROC_CURRENT;
                ticks_t now = hal_get_ticks();
                current_core->active_proc->proc_update(current_core->active_proc);

                if (PROC_CURRENT == proc) {
                    PROC_CURRENT->cpu_time += hal_get_ticks() - now;
                } else {
                    // proc switched itself out, so we can't account cpu time for it, it 
                    // should be accounted for in the yield/resume logic
                }
            }
        }
#else
        update_loaded_modules();
#endif

#if OS_CAPS(SYS_SCHEDULER)
        if (sys.board != NULL && OS_SCHEDULER_COUNT > 0) {
            // only update the first scheduler, the rest are updated by their own cores
            sys_scheduler_update(&__schedulers[0]);
        }
#endif        
        __os_end_frame();
    }
    sys.state = OS_STATE_RUNNING;
}

static code_t __main_loop() {
    code_t result = CODE_SUCCESS;

#if CFG(SYSTICK_ENABLED)
#if CFG_SYS_SYSTICK_HZ == 0
#error "CFG_SYS_SYSTICK_HZ must be set to a non-zero value when CFG_SYS_SYSTICK_ENABLED is enabled"
#endif
    debug("enabling systick update routine at %ims", CFG_SYS_SYSTICK_HZ);
    hal_sys_tick_register(__systick_handler, CFG_SYS_SYSTICK_HZ);
#endif

    while (sys.state < OS_STATE_STOP_REQUESTED) {
        __os_update();

#if CFG_SYS_UPDATE_INTERVAL_MS
        sleep_ms(CFG_SYS_UPDATE_INTERVAL_MS);
#endif
    }

    if (sys.state == OS_STATE_STOP_REQUESTED) {
        result = __os_shutdown();
    } else {
        // otherwise shutdown is already in progress
        // should we wait here for it to finish?
        // can it even be triggered externally?
    }

    return result;
}

static void __systick_handler(void) {
    // this is called in interrupt context, so we need to be careful about what we do here
    // we should only do the minimum amount of work necessary to handle the systick interrupt
    // and defer any other work to the main loop
    if (sys.state != OS_STATE_PAUSED && sys.state != OS_STATE_SLEEPING) {
        if (sys.state == OS_STATE_UPDATING) {
            // we are already in the middle of an update, so we can't start another one
            // just return and let the current update finish
            return;
        }

#if OS_CAPS_AND(IO_CPU, SYS_PROC)
        if (CPU_CORE_CURRENT_IN_IRQ_CONTEXT) {
            // we are in interrupt context, so we can't do anything that might block
            // just return and let the main loop handle the update
            return;
        }

        // otherwise force an os update to process the event queue, etc.
        __os_update();
#else
#error "SYSTICK handler requires IO_CPU and SYS_PROC capabilities"
#endif
    }
}

#endif

static void __continue_loading() {
    // during kernel initialization, we need to allow the system to process timed functions,
    // enqueued events, etc. until it is fully loaded and we determine whether the scheduler
    // takes over, or if we run the main loop ourselves
    // we do this by running a few frames of the os update loop
    __os_begin_frame();
    
    // during startup, we need to manually execute timed functions and process events
    // even if the scheduler is enabled, because the scheduler is not running yet to do it for us
    os_exec_timed_funcs(sys.clk.frame);
    // __event_coord.process_queued_events();

    __os_end_frame();
}



static code_t __os_shutdown() {
    code_t result = CODE_UNHANDLED;
    sys.state = OS_STATE_STOPPING;

#if OS_CAPS(SYS_SCHEDULER)
    for (int i = 0; i < OS_SCHEDULER_COUNT; i++) {
        sys_scheduler_t *sched = &__schedulers[i];
        if (sched->id == 0) {
            try(sys_scheduler_stop(sched));
        } else {
            try(sys_scheduler_stop_wait(sched));
        }
    }
#endif
    // TODO: stop any threads, coroutines, etc.
    // if (main_thread != NULL) {
    //     thread_stop(main_thread);
    // }

    try(module_sys_action(&sys, MOD_ACTION_STOP));
    try(module_sys_action(&sys, MOD_ACTION_DISPOSE));


    // TODO: check all processors for dispose functions and call them

    result = try(hal_sys_deinit());
    
    sys.state = OS_STATE_STOPPED;

    return result;
}

WEAK code_t hal_io_init() {
    return CODE_UNHANDLED;
}


static initialization_status_t __os_hal_init_status = INITIALIZATION_STATUS_UNINITIALIZED;

static code_t __os_hal_init() {
    if (__os_hal_init_status != INITIALIZATION_STATUS_UNINITIALIZED) return CODE_NO_CHANGE;
    __os_hal_init_status = INITIALIZATION_STATUS_INITIALIZING;

    // try_fail(hal_io_init());

    init_mem();
    // TODO: BUG: adding transient ops to hashtables and containers is causing a dependency loop
    // initializing atomic ops allocates a pool, which 
#if OS_CAPS(CORE_ATOMIC)
    __init_atomic_ops();
#endif
    try_fail_seq(
        hal_time_init(),
        hal_sys_init());
#if OS_CAPS(CORE_LOG)
    init_logging();
#endif
    
    __os_hal_init_status = INITIALIZATION_STATUS_INITIALIZED;

    return CODE_SUCCESS;
}


typedef struct {
    priority_t priority;
    startup_task_handler_t task_handler;
    char *name;
    void *args;
} startup_task_t;

static sortlist_t *__startup_tasks = NULL;
// static linklist_t *__startup_tasks = NULL;
static int __startup_task_count = 0;

// static int __startup_task_compare(datatype_comparison_t *comparison) {
//     startup_task_t *task_a = (startup_task_t *)comparison->a;
//     startup_task_t *task_b = (startup_task_t *)comparison->b;

//     return task_a->priority - task_b->priority;
// }

// TODO: add a dependencies argument? or allow vargs to be dependencies?
void add_startup_task(startup_task_handler_t task_handler, priority_t priority, char *name, void *args) {
    if (__startup_tasks == NULL) {
        if_not_try(__os_hal_init()) {
            fatal(CODE_UNINITIALIZED, "failed to initialize HAL");
            return;
        }

        // __startup_tasks = alloc_std.alloc0(sizeof(sortlist_t));
        __startup_tasks = MALLOC(sizeof(sortlist_t));
        sortlist_config_t list_cfg = SORTLIST_CONFIG();
        debug_name_set(&list_cfg, "startup_tasks");
        // TODO: BUG: linklist has a bug somewhere when it expands it's capacity. it seems like
        // pointers are being corrupted due to reallocating the list. you can see by reducing the
        // init_capacity below the number of startup tasks
        list_cfg.init_capacity = 12;
        // list_cfg.mem = &alloc_std;
        list_cfg.sort_dir = SORT_DIR_ASCENDING;
        list_cfg.item_type.datatype = DATATYPE_OBJECT;
        list_cfg.item_type.size_hint = sizeof(startup_task_t);
        list_cfg.auto_sort = false;
        // allow_duplicates is true because some startup tasks may be added multiple times with different args
        list_cfg.allow_duplicates = true;
        // list_cfg.compare = __startup_task_compare;
        list_cfg.compare = prioritizable_compare;

        log_config_t log_cfg = LOG_CONFIG();
        log_cfg.tag = "startup_tasks";
        list_cfg.log_config = &log_cfg;
        
        sortlist_init(__startup_tasks, &list_cfg);
        if (__startup_tasks == NULL) {
            fatal(CODE_ALLOC_FAIL, "failed to create startup tasks list");
            return;
        }
    }

    startup_task_t *task_entry = MALLOC(sizeof(startup_task_t));
    if (task_entry == NULL) {
        fatal(CODE_ALLOC_FAIL, "failed to allocate memory for startup task");
        return;
    }

    task_entry->task_handler = task_handler;
    task_entry->priority = priority;
    task_entry->name = name;
    task_entry->args = args;

    if_not_try(sortlist_add(__startup_tasks, task_entry)) {
        FREE(task_entry);
        fatal(CODE_ALLOC_FAIL, "failed to insert startup task into list");
        return;
    }

    __startup_task_count++; 
}

static void __on_kernel_loaded() {
    sys.state = OS_STATE_RUNNING;

    // TODO: there is a pretty major code fork if we're using the scheduler as opposed to having the
    // kernel run everything. the kernel code should be cleaned up to remove this fork as much
    // as possible because it's becoming harder to read and maintain, and there is a lot of duplicate
    // code paths that need to be kept in sync. 

#if OS_CAPS(SYS_SCHEDULER)
    code_t result = CODE_SUCCESS;
    info("kernel has finished loading, starting schedulers on all cpu cores");

    // start all schedulers, they will take over from here
    // load in a decrementing loop so the first cpu core (0.0) is started last since it is
    // the main core and where this code is running from
    // this ensures all other schedulers are started and running before we start the main one which
    // will take over the main loop
    for (inst_num_t icpu = BOARD_CPU_COUNT; icpu > 0; icpu--) {
        for (inst_num_t icore = BOARD_CPU_CORE_COUNT; icore > 0; icore--) {
            id8_t sched_id = ((icpu - 1) * BOARD_CPU_CORE_COUNT) + (icore - 1);
            sys_scheduler_t *sched = &__schedulers[sched_id];
            info("starting scheduler %i on cpu_core%i.%i", sched->id, icpu - 1, icore - 1);
            result = sys_scheduler_start(sched);
            if (FAILURE) {
                fatal(result, "failed to start scheduler %i on cpu_core%i.%i", sched->id, icpu - 1, icore - 1);
            } else {
                info("successfully started scheduler %i on cpu_core%i.%i", sched->id, icpu - 1, icore - 1);
            }
        }
    }
#else
    info("kernel has finished starting up, entering main loop");
    result = __main_loop();

    info("main loop has exited with code %i", result);
#endif
}

#if OS_CAPS(SYS_SCHEDULER)
sys_scheduler_t *sys_scheduler_find_by_core(cpu_core_t *core) {
    for (int i = 0; i < OS_SCHEDULER_COUNT; i++) {
        if (__schedulers[i].core == core) {
            return &__schedulers[i];
        }
    }
    return NULL;
}

sys_scheduler_t *sys_scheduler_find_by_core_num(inst_num_t core_num) {
    for (int i = 0; i < OS_SCHEDULER_COUNT; i++) {
        if (__schedulers[i].core->core_num == core_num) {
            return &__schedulers[i];
        }
    }
    return NULL;
}
#endif

static void __init_local_board() {
    if (sys.board != NULL) {
        error(CODE_INVALID_STATE, "board is already initialized");
        return;
    }

    debug("initializing board");
    sys.board = &BOARD_LOCAL;
    board_t *result = board_create_local();

    if (result != sys.board) {
        fatal(CODE_UNHANDLED, "failed to create board");
    }

#if OS_CAPS(SYS_SCHEDULER)
    for (int icpu = 0; icpu < BOARD_CPU_COUNT; icpu++) {
        for (int icore = 0; icore < BOARD_CPU_CORE_COUNT; icore++) {
            cpu_t *cpu = &sys.board->cpu[icpu];
            cpu_core_t *core = &cpu->cores[icore];
            id8_t sched_id = (icpu * BOARD_CPU_CORE_COUNT) + icore;

            if (sched_id == 0) {
                try(sys_scheduler_init(&__schedulers[sched_id], core, __os_begin_frame_handler, __os_end_frame_handler));
            } else {
                try(sys_scheduler_init(&__schedulers[sched_id], core, NULL, NULL));
            }
        }
    }
#endif
}

static void __init_board_callback(timed_func_t *timer) {
    __init_local_board();
}

static void __load_modules_callback(timed_func_t *timer) {
    *retval = load_registered_modules(&sys);

    if (*retval != CODE_SUCCESS) {
        fatal(*retval, "failed to load modules");
    }
}

#if !OS_CAPS(SYS_SCHEDULER)
static void __start_modules_callback(timed_func_t *timer) {
    *retval = start_registered_modules();

    if (*retval == CODE_SUCCESS) {
        timer->repeat_type = TIMED_REPEAT_NONE;
        __kernel_loaded = true;
    } else if (*retval == CODE_PARTIAL_SUCCESS) {
        timer->repeat_type = TIMED_REPEAT_REL_FRAME;
        timer->repeat = TIMED_ARGS_FRAME(FRAME_START_NEXT_MODULE);
    } else {
        fatal(*retval, "failed to start modules");
    }
}
#endif

code_t os_run() {    
    // init memory tracking
    mem_update_frame(0);

    sys.state = OS_STATE_INITIALIZING;
#ifdef SYSENV
    sys.id = SYSENV;
#else
    sys.id = 0x0;
#endif

#if !OS_CAPS(SYS_SCHEDULER)
    if (irq_enqueue_event_handler == NULL) {
        // setup default event queue handler for IRQs
        irq_enqueue_event_handler = __os_enqueue_event;
    }
#endif

    code_t __retval = CODE_SUCCESS;
    retval = &__retval;

// #if CFG(THREADING_ENABLED)
//     thread_schedulers_init();
//     main_thread = thread_create(THREAD_PRIORITY_MIN, &main_proc, NULL);

//     port_start_first_task();
// #endif

    stopwatch_init(&sys.clk, TIME_PREC_S, true);
    sys.clk.owner = &sys;
    
#if !OS_CAPS(SYS_SCHEDULER)
#if OS_CAPS(CORE_EVENTS)
    queue_config_t queue_args = QUEUE_CONFIG();
    debug_name_set(&queue_args, "os_event_queue");
    queue_args.init_capacity = 16;
    // log_config_t queue_log_config = LOG_CONFIG();
    // queue_args.log_config = &queue_log_config;
    event_queue_init(&__event_queue, &queue_args);

    try(event_coordinator_init(&__event_coord, __os_enqueue_event, __process_queued_events));
#endif
    
    pool_config_t pool_args = TYPED_POOL_CONFIG(queued_event_t);
    // pool_args.item_type = (container_item_type_t){DATATYPE_OBJECT, sizeof(queued_event_t)};
    debug_name_set(&pool_args, "os_event_pool");
    pool_args.auto_expand = true;
    pool_args.init_capacity = 16;
    pool_args.item_init.prealloc = true;
    pool_args.preserve_returned_values = true;
    // pool_args.log_config = &queue_log_config;
    try(event_pool_init(&__event_pool, &pool_args));
#endif

#if CFG(SYSCOMM_ENABLED)
    syscomm_init(&sys.comm);
#endif

    sys.state = OS_STATE_STARTING;

    __init_local_board();
    __run_startup_tasks();

    while (!__kernel_loaded && sys.state < OS_STATE_STOP_REQUESTED) {
        __continue_loading();

#if CFG_SYS_UPDATE_INTERVAL_MS
        sleep_ms(CFG_SYS_UPDATE_INTERVAL_MS);
#endif
    }

    __on_kernel_loaded();

    if (sys.state == OS_STATE_STOP_REQUESTED) {
        *retval = __os_shutdown();
    } else {
        // otherwise shutdown is already in progress
        // should we wait here for it to finish?
        // can it even be triggered externally?
    }

    return *retval;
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


#if !OS_CAPS(SYS_SCHEDULER)
/********* QUEUED EVENTS *********/
// TODO: move these somewhere else?
code_t __os_enqueue_event(event_args_t *eargs, event_handler_t dispose_callback) {
    validate(eargs->event != NULL);

    queued_event_t *qe = event_pool_take(&__event_pool);
    if (qe == NULL) {
        return error(CODE_NULL_REF, "failed to find queued_event in pool");
    }

    qe->event = eargs->event;
    qe->sender = eargs->sender;
    qe->args = eargs->args;
    qe->state = eargs->state;
    qe->dispose_callback = dispose_callback;

    if_not_try(event_queue_enqueue(&__event_queue, qe)) {
        return error(_os_code, "failed to enqueue event");
    } 

    debug("enqueued_event %p with event %p", qe, eargs->event);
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
        dispose_callback(&EVENT_ARGS(event, sender, args, state));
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
#endif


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
            FREE(task);
            __startup_task_count--;
            i++;
        }
        
        sortlist_dispose(__startup_tasks);
        FREE(__startup_tasks);
        __startup_tasks = NULL;

        debug("startup tasks completed, executed %i", i);
    } else {
        debug("no startup tasks to run");
    }
}

#if !OS_CAPS(SYS_SCHEDULER)
WEAK void yield() {
#if OS_CAPS(SYS_THREAD)
    thread_yield();
#elif OS_CAPS(SYS_PROC)
    if_try(proc_yield()) {
        if_try(context_store()) {
            // switch to the next proc using the scheduler
        }
    }
#else
    // nothing to yield to, simply process any queued events
#if OS_CAPS(CORE_EVENTS)
    __process_queued_events();
#endif

#endif
}
#endif


WEAK code_t hal_sys_translate_native_code(int native_code) {
    return native_code == 0 ? CODE_SUCCESS : CODE_ERROR;
}

WEAK int hal_sys_translate_os_code(code_t os_code) {
    return (int)os_code;
}

#endif
