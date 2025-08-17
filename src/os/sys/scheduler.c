#include "t3/hal/sys.h"
#include "t3/sys/core.h"
#include "t3/sys/scheduler.h"
#include "t3/sys/os.h"
#include "t3/perf.h"
#include "t3/core/time.h"
#include "t3/core/log.h"
#include "t3/core/mem.h"



#if OS_CAPS(SYS_SCHEDULER)

#define GET_CURRENT_CORE_ID() ((hal_cpu_get_id()) * BOARD_CPU_CORE_COUNT + hal_cpu_get_core_num())

// TODO: event_pool should be shared between cores, but the event_queue can be specific to each core

static void __exec_queued_event(sys_scheduler_t *self, queued_event_t *qe) {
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

    pool_return(&self->event_pool, qe);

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

static void __process_queued_events(sys_scheduler_t *self) {
    int max = self->event_queue.count;
    int i = 0;
    queued_event_t *qe = NULL;

    do {
        qe = event_queue_dequeue(&self->event_queue);
        if (qe != NULL) {
            __exec_queued_event(self, qe);
            i++;
        }
    } while (i < max && qe != NULL);
}

static void __scheduler_begin_frame(sys_scheduler_t *self) {
    // TODO: decide if log indentation is still a useful feature and if it should be
    // allowed on the global scope like this?
    // indent_to(0);
    // stopwatch_update(&sys.clk);
    // mem_update_frame(sys.frame);

#if MEASURE_OS_FRAME_TIME
    if (sys.clk.elapsed_ticks > OS_LONG_FRAME_TICKS) {
        warn("frame %llu took %llu ticks to complete", sys.clk.cur_frame, sys.clk.elapsed_ticks);
    }
#endif

    os_exec_timed_funcs(sys.clk.frame);
    __process_queued_events(self);

    PROF_END();
}

static void __scheduler_end_frame(sys_scheduler_t *self) {
    self->status = SYS_SCHEDULER_STATUS_IDLE;
    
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

code_t sys_scheduler_init(sys_scheduler_t *self, cpu_core_t *core) {
    self->id = core->id;
    self->status = SYS_SCHEDULER_STATUS_UNINITIALIZED;
    self->core = core;
    self->before_update = NULL;
    self->after_update = NULL;
    
    queue_config_t queue_args = QUEUE_CONFIG();
    debug_name_setf(&queue_args, "scheduler%d_event_queue", self->id);
    queue_args.init_capacity = 8;
    // log_config_t queue_log_config = LOG_CONFIG();
    // queue_args.log_config = &queue_log_config;
    try_fail(event_queue_init(&self->event_queue, &queue_args));
    
    pool_config_t pool_args = TYPED_POOL_CONFIG(queued_event_t);
    // pool_args.item_type = (container_item_type_t){DATATYPE_OBJECT, sizeof(queued_event_t)};
    debug_name_setf(&pool_args, "scheduler%d_event_pool", self->id);
    pool_args.auto_expand = true;
    pool_args.init_capacity = 8;
    pool_args.item_init.prealloc = true;
    pool_args.preserve_returned_values = true;
    // pool_args.log_config = &queue_log_config;
    try_fail(event_pool_init(&self->event_pool, &pool_args));

    self->status = SYS_SCHEDULER_STATUS_INITIALIZED;

    return CODE_SUCCESS;
}

code_t sys_scheduler_update(sys_scheduler_t *self) {
    if (self->core->procs.count == 0) {
        return CODE_NO_CHANGE;
    }
    
    self->status = SYS_SCHEDULER_STATUS_SCHEDULING;

    if (self->before_update != NULL) {
        code_t result = self->before_update(self);
        if (result != CODE_SUCCESS) {
            return result;
        }
    }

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

        if (self->core->procs.count > 0) {
            iterator_t itr;
            container_get_iterator(&self->core->procs.base.base, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_DIR_FORWARD);
            while (iterator_next(&itr)) {
                proc_t *proc = itr.current;
                if (proc->status == PROC_STATUS_DISPOSED) {
                    warn("proc %x is disposed but still in procs list, skipping update", proc->id);
                    continue;
                }

                if (proc->status == PROC_STATUS_READY) {
                    info("scheduler %i is starting proc %i", self->id, proc->id);
                    proc->status = PROC_STATUS_STARTING;

                    if (proc->proc_start != NULL) {
                        try_fail(proc->proc_start(proc));
                    }

                    if (proc->status >= PROC_STATUS_READY && proc->status <= PROC_STATUS_STOP_REQUESTED) {
                        proc->status = PROC_STATUS_RUNNING;
                    }
                }
                
                if (proc->run_mode == PROC_RUN_MODE_ASYNCHRONOUS) {
                    self->status = SYS_SCHEDULER_STATUS_RUNNING_PROC;
                    try(proc_monitor_async(proc));
                    self->status = SYS_SCHEDULER_STATUS_SCHEDULING;
                } else {
                    error(CODE_UNIMPLEMENTED, "proc.run_mode %i is not yet implemented", proc->run_mode);
                }
            }
        } else {
            sleep_ms(20);
        }
        
        __scheduler_end_frame(self);

        if (self->after_update != NULL) {
            code_t result = self->after_update(self);
            if (result != CODE_SUCCESS) {
                return result;
            }
        }

        return CODE_SUCCESS;
    }
}

static code_t __scheduler_run_synchronously(void *args) {
    sys_scheduler_t *self = (sys_scheduler_t *)args;

    while (self->status < SYS_SCHEDULER_STATUS_STOP_REQUESTED) {
        sys_scheduler_update(self);
    }

    if (self->status == SYS_SCHEDULER_STATUS_STOP_REQUESTED) {
        self->status = SYS_SCHEDULER_STATUS_STOPPING;
        debug("scheduler %p is stopping", self);

        self->status = SYS_SCHEDULER_STATUS_STOPPED;
    }

    return CODE_SUCCESS;
}

code_t sys_scheduler_start(sys_scheduler_t *self) {
    if (self->core->cpu->id == 0 && self->core->id == 0) {
        return error(CODE_INVALID_ACTION, "cannot run scheduler 0.0 independently, it is updated by the main OS loop");
    }

    if (self->status > SYS_SCHEDULER_STATUS_INITIALIZED) {
        return error(CODE_INVALID_STATE, "scheduler %p has already been started, status=%i", self, self->status);
    }

    id8_t core_id = GET_CURRENT_CORE_ID();

    if (self->core->id != core_id) {
        return error(CODE_INVALID_ACTION, "cannot run scheduler on a different CPU than the one it was created for");
    }

    info("scheduler %p is starting on core %i", self, self->core->id);

    return cpu_core_run(self->core, __scheduler_run_synchronously, self);
}

static code_t __sys_scheduler_stop(sys_scheduler_t *self, bool wait_for_stop) {
    validate(self->status > SYS_SCHEDULER_STATUS_INITIALIZED);

    if (self->status == SYS_SCHEDULER_STATUS_STOPPED) {
        return error(CODE_INVALID_STATE, "scheduler %p is already stopped", self);
    }

    self->status = SYS_SCHEDULER_STATUS_STOP_REQUESTED;

    if (GET_CURRENT_CORE_ID() == self->core->id) {
        info("scheduler %p had stop called from it's cpu_core, the scheduler cannot stop while this function is running.", self->core->id);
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
#endif