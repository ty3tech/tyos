#include "t3/core.h"
#include "t3/hal/sys.h"
#include "t3/sys/core.h"
#include "t3/sys/scheduler.h"
#include "t3/sys/context.h"
#include "t3/sys/kernel.h"
#include "t3/perf.h"
#include "t3/core/time.h"
#include "t3/core/log.h"
#include "t3/core/mem.h"
#include "t3/core/events.h"
#include "t3/hal/sys.h"
#include "t3/perf.h"



#if OS_CAPS(SYS_SCHEDULER)

#define GET_CURRENT_CORE_ID() ((hal_cpu_get_id()) * BOARD_CPU_CORE_COUNT + hal_cpu_get_core_num())
#define PROF_GROUP "SCHEDULER"

static void __clear_task(task_t *task, bool remove_from_list);


typedef struct {
    sys_scheduler_t *scheduler;
#if OS_CAPS(CORE_EVENTS)
    queue_t event_queue;
#endif
#if OS_CAPS(SYS_TASK)
    task_manager_t task_manager;
    sortlist_t tasks;
#endif
} sys_scheduler_state_t;

#if OS_CAPS(SYS_TASK)
typedef struct {
    task_t *task;
    timed_func_t *timer;
    id32_t timer_id;
    proc_t *proc;
    sys_scheduler_t *scheduler;
} sys_scheduler_task_state_t;
#endif

static sys_scheduler_state_t __scheduler_states[SYS_SCHEDULER_COUNT];
#if OS_CAPS(CORE_EVENTS)
static pool_t __event_pool;
#endif
#if OS_CAPS(SYS_TASK)
static pool_t __task_state_pool;
#endif

#define STATE (&__scheduler_states[SYS_SCHEDULER_CURRENT->id])
#if OS_CAPS(CORE_EVENTS)
#define EVENT_QUEUE (&STATE->event_queue)
#endif

// TODO: event queue code is redundant with kernel code, need to consolidate
code_t __enqueue_event(event_args_t *eargs, event_handler_t dispose_callback) {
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

    if_not_try(event_queue_enqueue(EVENT_QUEUE, qe)) {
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
    int max = EVENT_QUEUE->count;
    int i = 0;
    queued_event_t *qe = NULL;

    do {
        qe = event_queue_dequeue(EVENT_QUEUE);
        if (qe != NULL) {
            __exec_queued_event(qe);
            i++;
        }
    } while (i < max && qe != NULL);
}

#if OS_CAPS(SYS_TASK)
static code_t __process_tasks(sys_scheduler_t *self) {
    if (STATE->tasks.count > 0) {
        try(sortlist_sort(&STATE->tasks));

        iterator_t itr;
        container_get_iterator(&STATE->tasks.base.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD);
        while (iterator_next(&itr)) {
            task_t *task = itr.current;
            if (task == NULL) {
                error(CODE_NULL_REF, "__process_tasks: task in list is NULL, skipping");
                continue;
            }

            if (task->is_completed) {
                // task is already completed, just remove it
                // if the task was awaited asynchronously, we need to resume it
                if (has_all_flags(task->flags, TASK_AWAIT_FLAG_ASYNC)) {
                    // async await, just call the resume function
                    if (task->resume != NULL) {
                        task->resume(task);
                    }
                } else {
                    // sync await, we need to yield the current context to the task's context
                    if (task->resume != NULL) {
                        // save the current context and switch to the task's context
                        task->resume(task);
                    }

                    // TODO: resume context
                }

                // resets the task and releases it's resources without removing it from the list
                // so that we may safely continue iterating. all completed tasks will be removed
                // from the list at the end of the frame
                __clear_task(task, false);

                continue;
            }
        }
    }
}
#endif

static void __scheduler_begin_frame(sys_scheduler_t *self) {
    PROF_BEGIN("__scheduler_begin_frame", PROF_GROUP)

    if (self->before_update != NULL) {
        try(self->before_update(self));
    }
    
#if MEASURE_OS_FRAME_TIME
    if (sys.clk.elapsed_ticks > OS_LONG_FRAME_TICKS) {
        warn("frame %llu took %llu ticks to complete", sys.clk.cur_frame, sys.clk.elapsed_ticks);
    }
#endif
    hal_sys_update(self->core->core_num);

#if OS_CAPS(SYS_SYSCOM)
    syscomm_update(&sys.comm);
#endif  

/* 
    TODO: what should the order of operation here be? we have several types of units of work 
    to process, including:
    - timed functions
    - events
    - tasks
    - processes/modules (if using SYS_PROC/SYS_MODULE)
    - threads (if using SYS_THREAD)
    - other system updates (e.g. syscomm, etc.)
    - etc.
    The order in which these are processed can have significant impact on system behavior,
    especially in a real-time or multi-threaded environment.
    A possible order of operation could be:
    1. Timed functions: These are often time-critical and should be processed first to
       ensure they run as close to their scheduled time as possible.
    2. Events: Process any queued events next, as they may trigger actions that need
       to be handled before other work is done.
    3. Tasks: Process tasks next, as they may represent work that needs to be done
       in response to events or timed functions.
    4. Processes/Modules: If using SYS_PROC or SYS_MODULE, update these next,
       as they may represent higher-level application logic that needs to run.
    5. Threads: If using SYS_THREAD, update threads next, as they may represent
       concurrent work that needs to be done.
    6. Other system updates: Finally, perform any other system updates that need
       to be done, such as updating system state, handling IO, etc.
    This order ensures that time-critical work is done first, followed by event-driven
    work, and finally higher-level application logic. However, the optimal order may
    vary depending on the specific requirements and behavior of the system being built.

    This could also be user configurable, allowing the developer to specify the order
    of operations based on the needs of their application.

    Another approach could be instead of processing all units of each type in one pass,
    combine them into a list based on priority or some other criteria, and then process them in that order.
    So we might process a high priority task first, then a lower priority timed function, then an event, etc.
    This would allow for more fine-grained control over the order of operations, but would also
    add complexity to the scheduler.
*/
#if OS_CAPS(SYS_TASK)
    __process_tasks(self);
#endif

    os_exec_timed_funcs(sys.clk.frame);
    __process_queued_events(self);

    PROF_END();
}

static code_t __clear_active_proc(sys_scheduler_t *self) {
    if (self->core->active_proc != NULL) {
        if (proc_is_active(self->core->active_proc)) {
            // current active proc is still active, we need to yield it
            try_fail(proc_yield(self->core->active_proc));
        }
        self->core->active_proc = NULL;
        return CODE_SUCCESS;
    }
    return CODE_NO_CHANGE;
}

static bool __proc_disposed_predicate(void *value, void *args) {
    if (value == NULL) return false;

    proc_t *proc = (proc_t *)value;
    return proc->status == PROC_STATUS_DISPOSED;
}

static void __sys_scheduler_task_state_reset(sys_scheduler_task_state_t *state) {
    if (state != NULL) {
        state->task = NULL;
        state->timer = NULL;
        state->timer_id = ID32_INVALID;
        state->proc = NULL;
        state->scheduler = NULL;
    }
}

static void __clear_task(task_t *task, bool remove_from_list) {
    if (task == NULL) {
        warn("__clear_task: task is null");
        return;
    }

    sys_scheduler_task_state_t *task_state = task->state;
    if (task_state == NULL) {
        warn("__clear_task: task state is null");
        return;
    }

    if (task_state->timer_id != ID32_INVALID) {
        // remove the timer
        try(os_stop_timed_func(task_state->timer_id));
    }

    __sys_scheduler_task_state_reset(task_state);

    // return the task state to the pool
    if (!pool_return(&__task_state_pool, task_state)) {
        warn("__clear_task: failed to return task state to pool");
    }
    task->context = NULL;

    // this may be called from an iterator function so we need to be careful about modifying the list while iterating
    // only remove the task from the list if instructed to do so
    if (remove_from_list) {
        // remove the task from the list
        if (sortlist_remove(&STATE->tasks, task) == CODE_SUCCESS) {
            debug("__clear_task: removed task %p", task);
        } else {
            warn("__clear_task: failed to remove task %p from list", task);
        }
    }
}

static bool __task_completed_predicate(void *value, void *args) {
    if (value == NULL) return false;

    task_t *task = (task_t *)value;

    if (task->is_completed && task->context != NULL) {
        warn("__task_completed_predicate: task %p is completed but context is not NULL, indicating it was never cleared. clearing context from inside iterator compare function...", task);
        __clear_task(task, false);
    }
    
    // a task is considered completed if it has been marked as completed, or if its context is NULL
    // which indicates it has been cleared, likely due to a timeout or being manually cancelled
    // either way, it is no longer active and can be removed from the list
    return task->is_completed || task->context == NULL;
}

static void __scheduler_end_frame(sys_scheduler_t *self) {
    self->status = SYS_SCHEDULER_STATUS_IDLE;
    __clear_active_proc(self);
    // take the procs that have ended off the list. they are collected first and removed
    // through the sortlist: removing through the base container (container_remove_all)
    // left the sortlist's own count behind, and the next add failed its check.
    proc_t *ended[CPU_CORE_MAX_PROCS > 0 ? CPU_CORE_MAX_PROCS : 8];
    int ended_count = 0;
    iterator_t ended_itr;
    container_get_iterator(&self->core->procs.base.base, &ended_itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD);
    while (iterator_next(&ended_itr) && ended_count < (int)(sizeof(ended) / sizeof(ended[0]))) {
        proc_t *proc = ended_itr.current;
        // stopped without a dispose handler stays STOPPED, it has ended all the same
        if (proc != NULL && (proc->status == PROC_STATUS_STOPPED || proc->status == PROC_STATUS_DISPOSED)) {
            ended[ended_count++] = proc;
        }
    }
    for (int i = 0; i < ended_count; i++) {
        try(cpu_core_remove_proc(self->core, ended[i]));
    }

#if OS_CAPS(SYS_TASK)
    container_remove_all(&STATE->tasks.base.base, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, __task_completed_predicate, NULL);
    // this removes through the base container, which does not know the count the sortlist
    // keeps for itself. bring it back in step, or the next sortlist_add fails its check.
    STATE->tasks.count = STATE->tasks.base.count;
#endif

    if (self->after_update != NULL) {
        try(self->after_update(self));
    }
}

static void __systick_handler(void) {
    // this is where the scheduler has a chance to interrupt the current process and switch to another one, etc. 
    // it's also where we would want to process any events that have been queued, etc.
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

#else
#error "SYSTICK handler requires IO_CPU and SYS_PROC capabilities"
#endif
    }
}

static void __on_task_timer_elapsed(timed_func_t *timer) {
    sys_scheduler_task_state_t *task_state = timer->state;

    if (task_state == NULL) {
        error(CODE_NULL_REF, "__on_task_timer_elapsed: task_state is NULL");
        return;
    }
    task_t *task = task_state->task;
    if (task == NULL) {
        error(CODE_NULL_REF, "__on_task_timer_elapsed: task is NULL");
        return;
    }
    if (task_state->timer_id != timer->id) {
        error(CODE_INVALID_STATE, "__on_task_timer_elapsed: timer ID mismatch (expected %d, got %d)", task_state->timer_id, timer->id);
        return;
    }

    if (!task->is_completed) {
        // the task has timed out while awaiting completion
        task->result = CODE_TIMEOUT;
        
        if (has_flags(TASK_AWAIT_FLAG_ASYNC, task->flags)) {
            // async await, just call the resume function
            if (task->resume != NULL) {
                task->resume(task);
            }
        } else {
            // sync await, we need to yield the current context to the task's context
            if (task->resume != NULL) {
                // save the current context and switch to the task's context
                task->resume(task);
            }
        }
    }

    if (task_state->scheduler->status < SYS_SCHEDULER_STATUS_SCHEDULING) {
        // only safe to clear the task if the scheduler is not currently scheduling/running tasks
        __clear_task(task, task_state->scheduler->status < SYS_SCHEDULER_STATUS_SCHEDULING);
    }
}

static code_t __add_task(task_manager_t *task_mgr, task_t *task, ticks_t timeout) {
    validatecs(task_mgr != NULL, CODE_NULL_REF, "__add_task: task_mgr is NULL");
    validatecs(task != NULL, CODE_NULL_REF, "__add_task: task is NULL");

    sys_scheduler_t *scheduler = task_mgr->impl;
    validatecs(scheduler != NULL, CODE_NULL_REF, "__add_task: task_mgr impl is NULL");
    validatecsf(scheduler == SYS_SCHEDULER_CURRENT, CODE_INVALID_STATE, "__add_task: task_mgr impl is not the current scheduler (expected %d, got %d)", SYS_SCHEDULER_CURRENT->id, scheduler->id);


    sys_scheduler_task_state_t *task_state = pool_take(&__task_state_pool);
    if (task_state == NULL) {
        return error(CODE_NULL_REF, "__add_task: failed to get task state from pool");
    }

    try_fail(sortlist_add(&STATE->tasks, task));
    task_state->task = task;
    task_state->proc = PROC_CURRENT;
    task_state->scheduler = scheduler;
    task->context = task_state;

    if (timeout > 0) {
        os_timed_func(ID32_INVALID, TIMED_TRIGGER_DELAY, (timed_args_t){ .ticks = timeout }, 
            TIMED_REPEAT_NONE, (timed_args_t){ .ticks = 0 }, PRIORITY_DEFAULT,
            __on_task_timer_elapsed, task_state);
    } else {
        task_state->timer = NULL;
        task_state->timer_id = ID32_INVALID;
    }

    return CODE_SUCCESS;
}

static code_t __complete_task(task_manager_t *self, task_t *task) {
    if (task == NULL) {
        return error(CODE_NULL_REF, "__complete_task: task is NULL");
    }
    task->is_completed = true;

    // the actual processing of the completed task is deferred to the start of the next frame
    // to avoid issues with modifying the task list while iterating over it,
    // or calling the resume function in an unexpected context or interrupt, etc.

    // // if the task was awaited asynchronously, we need to resume it
    // if (has_all_flags(task->flags, TASK_AWAIT_FLAG_ASYNC)) {
    //     // async await, just call the resume function
    //     if (task->resume != NULL) {
    //         task->resume(task);
    //     }
    // } else {
    //     // sync await, we need to yield the current context to the task's context
    //     if (task->resume != NULL) {
    //         // save the current context and switch to the task's context
    //         task->resume(task);
    //     }
    // }

    // __remove_task(task);

    return CODE_SUCCESS;
}

/*
    there are several factors to consider when comparing tasks for scheduling:
    [PRIMARY FACTORS]
    - completion status: completed tasks are always scheduled after incomplete tasks
        so if one task is completed and the other is not, the completed task is always "greater"
    - priority: higher priority tasks should be scheduled before lower priority tasks in general
        this is the primary factor and carries the most weight
    [SECONDARY FACTORS]
    - context (process/thread/etc.): tasks associated with a process or thread should take into account
        a few additional factors related to that process/thread. if both tasks are associated with a
        context, this factor carries a little more weight, but if only one task is associated with a
        context, it is still a minor factor.
    -- context priority: tasks associated with higher priority context gain more weight
    -- cpu credit: if a context has cpu credit (or deficit), this should also be taken into account
        to help balance cpu usage among tasks. tasks associated with a context that has
        higher cpu credit should be favored, while those with a deficit should be deprioritized.
        this is a minor factor compared to priority, but can help improve overall system responsiveness
        and fairness among tasks.
*/
static int __task_compare(datatype_comparison_t *comparison) {
    if (comparison == NULL || comparison->a == NULL || comparison->b == NULL) {
        warn("task_compare: comparison or one of its values is null");
        return 0;
    }

    task_t *taska = (task_t *)comparison->a;
    task_t *taskb = (task_t *)comparison->b;

    if (taska->is_completed && !taskb->is_completed) {
        return 1; // completed tasks are "greater" than incomplete tasks
    } else if (!taska->is_completed && taskb->is_completed) {
        return -1; // incomplete tasks are "less" than completed tasks
    } else {
        // both are either completed or not completed, start by comparing priority
        int weight = taska->priority - taskb->priority;

        // then take into account the process/thread that the task is associated with, if any
        proc_t *proca = (proc_t *)taska->context;
        proc_t *procb = (proc_t *)taskb->context;
        if (proca != NULL && procb != NULL) {
            weight += (proca->priority - procb->priority);

            int64_t credit_diff = proca->cpu_credit - procb->cpu_credit;
            weight += (credit_diff / 100); // scale down credit difference to avoid overwhelming priority difference
        } else if (proca != NULL && procb == NULL) {
            weight += proca->priority / 10; // tasks associated with a proc are "greater" than those without
            weight += proca->cpu_credit / 1000;
        } else if (proca == NULL && procb != NULL) {
            weight -= procb->priority / 10; // tasks associated with a proc are "greater" than those without
            weight += procb->cpu_credit / 1000;
        }

        if (weight == 0) {
            // if all factors are equal, we have to choose one arbitrarily.
            // we can either randomize this, or always favor one side.
            // for simplicity, we'll just favor taska.
            return 1;
        } else {
            return weight;
        }
    }
}

code_t sys_scheduler_init(sys_scheduler_t *self, cpu_core_t *core, 
    code_t (*before_update)(sys_scheduler_t *self), code_t (*after_update)(sys_scheduler_t *self)) {
    validatecs(self != NULL, CODE_NULL_REF, "sys_scheduler_init: self is null");
    validatecs(core != NULL, CODE_NULL_REF, "sys_scheduler_init: core is null");
    validatecsf(core->id < SYS_SCHEDULER_COUNT, CODE_INVALID_ID, "core id %d is out of range, max is %d", core->id, SYS_SCHEDULER_COUNT - 1);

    // allocations are accounted to the proc that is running from here on
    proc_install_mem_owner();

    self->id = core->id;
    self->status = SYS_SCHEDULER_STATUS_UNINITIALIZED;
    self->core = core;
    self->before_update = before_update;
    self->after_update = after_update;

    event_coordinator_init(&self->events, __enqueue_event, __process_queued_events);

#if OS_CAPS(SYS_TASK)
    try_fail(task_manager_init(&STATE->task_manager, self, __add_task, __complete_task));
    
    sortlist_config_t task_list_config = SORTLIST_CONFIG();
    task_list_config.item_type.datatype = DATATYPE_OBJECT;
    task_list_config.item_type.size_hint = sizeof(task_t);
    task_list_config.compare = __task_compare;
    task_list_config.init_capacity = 8;
    task_list_config.auto_expand = true;
    task_list_config.allow_duplicates = false;
    task_list_config.auto_sort = false; // we will sort manually when ready to process tasks
    debug_name_setf(&task_list_config, "scheduler%d_tasks", self->id);
    try_fail(sortlist_init(&STATE->tasks, &task_list_config));
#endif

#if OS_CAPS(CORE_EVENTS)
    queue_config_t queue_args = QUEUE_CONFIG();
    debug_name_setf(&queue_args, "scheduler%d_event_queue", self->id);
    queue_args.init_capacity = 8;
    // log_config_t queue_log_config = LOG_CONFIG();
    // queue_args.log_config = &queue_log_config;
    try_fail(event_queue_init(EVENT_QUEUE, &queue_args));
#endif

    self->status = SYS_SCHEDULER_STATUS_INITIALIZED;

    return CODE_SUCCESS;
}

static void __sys_scheduler_terminate_proc(sys_scheduler_t *self, proc_t *proc) {
    info("terminating proc %x", proc->id);

    if_not_try(proc_stop(proc)) {
        warn("proc %x failed to stop gracefully, forcing exit", proc->id);
        if_not_try(proc_exit(proc, CODE_INVALID_STATE)) {
            error(_os_code, "proc %x failed to forcefully exit. killing it.", proc->id);
            // disposed procs will be removed on the next frame
            proc->status = PROC_STATUS_DISPOSED;
        }
    }
}

code_t sys_scheduler_update(sys_scheduler_t *self) {
    if (self->core->procs.count == 0) {
        return CODE_NO_CHANGE;
    }
    
    self->status = SYS_SCHEDULER_STATUS_SCHEDULING;

    // this is already called in __scheduler_begin_frame and causing a double update trigger
    // if (self->before_update != NULL) {
    //     code_t result = self->before_update(self);
    //     if (result != CODE_SUCCESS) {
    //         return result;
    //     }
    // } 

    if (sys.state == OS_STATE_PAUSED) {
        nop();
        return CODE_NO_CHANGE;
    } else if (sys.state == OS_STATE_SLEEPING) {
        sleep_ticks(100);
        return CODE_NO_CHANGE;
    } else {
#if CFG_USR_THREADING_ENABLED
        if (thread_scheduler_update(thread_scheduler_current())) {
            port_switch_context();
        }
#endif
        __scheduler_begin_frame(self);

        iterator_t itr;
        container_get_iterator(&self->core->procs.base.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD);
        while (iterator_next(&itr)) {
            self->status = SYS_SCHEDULER_STATUS_SCHEDULING;
            proc_t *proc = itr.current;

            if (proc == NULL) {
                error(CODE_NULL_REF, "proc in procs list is NULL, skipping");
                continue;
            } else if (proc->status == PROC_STATUS_DISPOSED) {
                warn("proc %x is disposed but still in procs list, skipping update", proc->id);
                continue;
            } else if (proc->status == PROC_STATUS_INIT) {
                warn("proc %x is in INIT status but still in procs list, skipping update", proc->id);
                continue;
            } else if (proc->cpu_core != NULL && proc->cpu_core != self->core) {
                warn("proc %x is assigned to core%i but is in core%i's procs list, skipping update", proc->id, proc->cpu_core->id, self->core->id);
                continue;
            } else if (proc->status == PROC_STATUS_STOP_REQUESTED) {
                // the proc was asked to end (proc_request_exit, proc_stop): let it clean up,
                // then exit it with the code that was asked for. it is removed from the
                // procs list at the end of the frame.
                code_t exit_code = (proc->retval == CODE_IN_PROGRESS) ? CODE_SUCCESS : proc->retval;
                __clear_active_proc(self);
                proc->status = PROC_STATUS_STOPPING;
                if (proc->proc_stop != NULL) {
                    try(proc->proc_stop(proc));
                }
                proc->status = PROC_STATUS_STOPPING;
                try(proc_exit(proc, exit_code));
                continue;
            } else if (proc->status == PROC_STATUS_STOPPED || proc->status == PROC_STATUS_STOPPING) {
                // proc is stopping or stopped, so we should not try to run it
                // it will be removed from the procs list on the next frame
                continue;
            } else if (proc->status == PROC_STATUS_DISPOSING) {
                // proc is disposing, so we should not try to run it
                // it will be removed from the procs list on the next frame
                continue;
            } else if (proc->status == PROC_STATUS_PAUSED) {
                // proc is paused, so we should not try to run it
                // it will be resumed when unpaused
                continue;
            }

            __clear_active_proc(self);

            cpu_core_active_proc_set(self->core, proc);

            if (proc->status == PROC_STATUS_READY && proc->proc_start) {
                info("scheduler %i is starting proc %i", self->id, proc->id);
                self->status = SYS_SCHEDULER_STATUS_RUNNING_PROC;
                proc->status = PROC_STATUS_STARTING;
                
                if_not_try(proc_start(proc)) {
                    error(_os_code, "proc %x failed to start, disposing of it", proc->id);
                    __sys_scheduler_terminate_proc(self, proc);
                    continue;
                }

                if (proc->status == PROC_STATUS_STARTING) {
                    // proc did not change it's status, so we assume it is now running
                    proc->status = PROC_STATUS_RUNNING;
                }
                // proc has already received it's cpu time for this frame, so move on
                continue;
            } else {
                if (proc->run_mode == PROC_RUN_MODE_SYNCHRONOUS) {
                    error(CODE_UNIMPLEMENTED, "proc %x is set to PROC_RUN_MODE_SYNCHRONOUS but has no start function, so will never execute. disposing of it.", proc->id);
                    __sys_scheduler_terminate_proc(self, proc);
                    continue;
                }
                // no start function, so we assume the proc is now running
                proc->status = PROC_STATUS_RUNNING;
            }

            if (proc->status != PROC_STATUS_RUNNING) {
                // proc is no longer in a running state, so we will skip and come back to it later
                continue;
            }

            if (proc->run_mode == PROC_RUN_MODE_SYNCHRONOUS) {
                if (proc->proc_update != NULL) {
                    warn("proc %x is set to run synchronously but has an update function, which is not supported. it has already run it's entry function and will now exit.", proc->id);
                }
                __sys_scheduler_terminate_proc(self, proc);
                continue;
            } else if (proc->run_mode == PROC_RUN_MODE_ASYNCHRONOUS) {
                if (proc->proc_update == NULL) {
                    error(CODE_INVALID_STATE, "proc %x has no update function but is set to run asynchronously. since it's entry function has already run, it will now be disposed of.", proc->id);
                    __sys_scheduler_terminate_proc(self, proc);
                    continue;
                }
                
                self->status = SYS_SCHEDULER_STATUS_RUNNING_PROC;

                ticks_t now = hal_get_ticks();
                code_t update_result = try(proc_update(proc));
                if (IS_FAILURE(update_result) && proc->status == PROC_STATUS_RUNNING) {
                    // a failed update ends the proc with that code, unless its error
                    // handler says to carry on
                    code_t exit_code = update_result;
                    if (proc->proc_error != NULL) {
                        exit_code = proc->proc_error(proc, update_result);
                    }
                    if (exit_code != CODE_SUCCESS) {
                        error(exit_code, "proc %x (%s) failed in update and is ended", proc->id, proc->name);
                        try(proc_request_exit(proc, exit_code));
                    }
                }

                if (PROC_CURRENT == proc) {
                    PROC_CURRENT->cpu_time += hal_get_ticks() - now;
                } else {
                    // proc switched itself out, so we can't account cpu time for it, it 
                    // should be accounted for in the yield/resume logic
                }
                
            } else {
                error(CODE_UNIMPLEMENTED, "proc.run_mode %i is not yet implemented", proc->run_mode);
            }
        }
        
        __scheduler_end_frame(self);

        if (self->after_update != NULL) {
            return self->after_update(self);
        }

        return CODE_SUCCESS;
    }
}

static code_t __scheduler_run_synchronously(void *args) {
    sys_scheduler_t *self = (sys_scheduler_t *)args;

    validatec(self != NULL, CODE_NULL_REF);
    
#if OS_CAPS(SYS_SYSTICK)
    debug("scheduler%d enabling systick update routine at %i ticks", self->id, CFG_SYS_SYSTICK_HZ);
    try_fail(hal_sys_tick_register(__systick_handler, CFG_SYS_SYSTICK_HZ));

    verbose("scheduler%d systick enabled at %i ticks", self->id, CFG_SYS_SYSTICK_HZ);
#endif

    uint32_t *sp = cpu_core_get_sp();
    info("scheduler %p is now running synchronously on core%i with sp=%p", self, self->core->id, sp);

    while (self->status < SYS_SCHEDULER_STATUS_STOP_REQUESTED) {
        try(sys_scheduler_update(self));
#if CFG_SYS_UPDATE_INTERVAL_MS
        sleep_ms(CFG_SYS_UPDATE_INTERVAL_MS);
#endif
    }

    if (self->status == SYS_SCHEDULER_STATUS_STOP_REQUESTED) {
        self->status = SYS_SCHEDULER_STATUS_STOPPING;
        debug("scheduler %p is stopping", self);

        self->status = SYS_SCHEDULER_STATUS_STOPPED;
    }

    return CODE_SUCCESS;
}

code_t sys_scheduler_start(sys_scheduler_t *self) {
    // if (self->core->cpu->id == 0 && self->core->id == 0) {
    //     return error(CODE_INVALID_ACTION, "cannot run scheduler 0.0 independently, it is updated by the main OS loop");
    // }

    if (self->status > SYS_SCHEDULER_STATUS_INITIALIZED) {
        return error(CODE_INVALID_STATE, "scheduler %p has already been started, status=%i", self, self->status);
    }

    id8_t current_core_id = GET_CURRENT_CORE_ID();

    // if (self->core->id != core_id) {
    //     return error(CODE_INVALID_ACTION, "cannot run scheduler on a different CPU than the one it was created for");
    // }

    info("scheduler%d is starting on core %i", self->id, self->core->id);

    if (self->core->id == current_core_id) {
        // if the target core is the current core, we can just run the scheduler directly
        return __scheduler_run_synchronously(self);
    } else {
        // otherwise we need to run the scheduler on the target core
        return cpu_core_run(self->core, __scheduler_run_synchronously, self);
    }
}

static code_t __sys_scheduler_stop(sys_scheduler_t *self, bool wait_for_stop) {
    validate(self->status > SYS_SCHEDULER_STATUS_INITIALIZED);

    if (self->status == SYS_SCHEDULER_STATUS_STOPPED) {
        return error(CODE_INVALID_STATE, "scheduler%d is already stopped", self->id);
    }

    self->status = SYS_SCHEDULER_STATUS_STOP_REQUESTED;

    if (GET_CURRENT_CORE_ID() == self->core->id) {
        info("scheduler%d had stop called from it's cpu_core, the scheduler cannot stop while this function is running.", self->id);
        return CODE_IN_PROGRESS;
    }

    while (wait_for_stop && self->status < SYS_SCHEDULER_STATUS_STOPPED) {
        // wait for the scheduler to stop
        nop();
    }

    return CODE_SUCCESS;
}

code_t sys_scheduler_stop(sys_scheduler_t *self) {
    return __sys_scheduler_stop(self, false);
}

code_t sys_scheduler_stop_wait(sys_scheduler_t *self) {
    return __sys_scheduler_stop(self, true);
}

bool sys_scheduler_is_running(sys_scheduler_t *self) { 
    return self->status >= SYS_SCHEDULER_STATUS_IDLE && self->status <= SYS_SCHEDULER_STATUS_RUNNING_PROC; 
}

void yield() {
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

static bool __scheduler_initialized = false;
static void __init_scheduler() {
    if (__scheduler_initialized) return;
    __scheduler_initialized = true;

#if OS_CAPS_OR(CORE_EVENTS, SYS_TASK)
    pool_config_t pool_args = TYPED_POOL_CONFIG(queued_event_t);
    pool_args.item_type.datatype = DATATYPE_OBJECT;
    pool_args.auto_expand = true;
    pool_args.init_capacity = 8;
    pool_args.item_init.prealloc = true;
    pool_args.preserve_returned_values = true;
    // pool_args.log_config = &queue_log_config;

#if OS_CAPS(CORE_EVENTS)
    pool_args.item_type.size_hint = sizeof(queued_event_t);
    debug_name_set(&pool_args, "scheduler_event_pool");
    if_not_try(event_pool_init(&__event_pool, &pool_args)) {
        hal_sys_panic(CODE_INIT_FAIL, "__init_scheduler: failed to initialize event_pool");
    }
#endif

#if OS_CAPS(SYS_TASK)
    pool_args.item_type.size_hint = sizeof(sys_scheduler_task_state_t);
    debug_name_set(&pool_args, "scheduler_task_state_pool");
    if_not_try(event_pool_init(&__task_state_pool, &pool_args)) {
        hal_sys_panic(CODE_INIT_FAIL, "__init_scheduler: failed to initialize task_state_pool");
    }
#endif
#endif
}


#endif