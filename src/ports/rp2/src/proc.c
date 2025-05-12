#include "t3/rp2/proc.h"
#include "t3/sys/scheduler.h"



#if OS_CAPS(SYS_PROC)

#define CORE_SYNC_FLAG 951

proc_t *core0_async_proc = NULL;
proc_t *core1_async_proc = NULL;


#define ASYNC_PROC_GET(n) \
    (n == 0 ? core0_async_proc : \
    (n == 1 ? core1_async_proc : NULL))

#define ASYNC_PROC_SET(n, proc) \
    if (n == 0) { \
        core0_async_proc = proc; \
    } else if (n == 1) { \
        core1_async_proc = proc; \
    } else { \
        raise_error_msgf("invalid core number %i", n); \
    }


#define ASYNC_PROC ASYNC_PROC_GET(get_core_num())


static bool __wait_async() {
    debug("core%i awaiting ready flag...", get_core_num());
    uint32_t sync = multicore_fifo_pop_blocking();

    if (sync != CORE_SYNC_FLAG) {
        raise_error_msgf("CORE0: invalid flag from core1: %i", sync);
        return false;
    } else {
        debug("core%i received ready flag", get_core_num());
        return true;
    }
}

static void __ready_async() {
    debug("core%i sending ready flag...", get_core_num());
    multicore_fifo_push_blocking(CORE_SYNC_FLAG);
    debug("core%i ready flag sent", get_core_num());
}

static void __run_async_proc() {
    proc_t *proc = ASYNC_PROC;
    if (proc != NULL) {
        ASYNC_PROC_SET(proc->cpu_core->id, NULL);
        debug("running async proc %x on core%i...", proc->id, get_core_num());

        __ready_async();
        __wait_async();
        
        sys_scheduler_t *sched = sys_scheduler_find_by_core(proc->cpu_core);
        
        if (sched != NULL) {
            if (sched->status < SYS_SCHEDULER_STATUS_PAUSED) {
                sys_scheduler_start(sched);
            } else {
                // should not reach here, this should only be run by the first proc added
                // to the core, so the scheduler should not be running yet
                error(CODE_INVALID_STATE, "scheduler %p is already running on core%i", sched, proc->cpu_core->id);
            }
        } else {
            error(CODE_NULL_REF, "proc %x has no scheduler and will run synchronously", proc->id);
            proc_monitor(proc);
        }
    } else {
        error(CODE_NULL_REF, "no async proc to run on core%i", get_core_num());
    }
}


code_t hal_proc_run_async(proc_t *proc) {
    if (proc->status > PROC_STATUS_READY) {
        return error(CODE_INVALID_STATE, "proc %x is already running with status: %i", proc->id, proc->status);
    }

    // if (proc->cpu_core != NULL) {
    //     return error(CODE_INVALID_ACTION, "proc %x is already running on core %i", proc->id, proc->cpu_core->id);
    // }

    inst_num_t current_core_id = get_core_num();
    if (proc->cpu_core->id == current_core_id) {
        return error(CODE_INVALID_ACTION, "hal_proc_run_async: proc cannot run on the same core as the caller");
    }

    if (proc->cpu_core->id == 0) {
        // core 0 procs run within the main loop, no need to launch any cores
        return CODE_SUCCESS;
    } else if (proc->cpu_core->id == 1) {
        if (proc->cpu_core->procs.count == 0) {
            // first proc on core 1, need to reset and launch core 1
            // TODO: is the reset needed here on the first run?
            rp2_cpu_core1_reset();
            
            // set the proc var so we can find if from within the core
            ASYNC_PROC_SET(proc->cpu_core->id, proc);

            debug("launching proc %x on core%i...", proc->id, proc->cpu_core->id);
            multicore_launch_core1(__run_async_proc);
            sleep_ms(100);

            if (__wait_async()) {
                __ready_async();
            }
        } // else at least one proc is running on core 1, so we can just launch the new proc

        return CODE_SUCCESS;
    } else {
        return error(CODE_INVALID_ACTION, "hal_proc_run_async: invalid core number %i", proc->cpu_core->id);
    }
}

#endif