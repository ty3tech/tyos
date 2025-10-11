#include "t3/rp2/proc.h"
#include "t3/rp2/cpu.h"
#include "t3/rp2/board.h"
#include "t3/sys/scheduler.h"
#include "t3/sys/os.h"
#include "t3/io/board.h"



#if OS_CAPS(SYS_PROC)

#define CORE_SYNC_FLAG ((uint32_t)951)

proc_t *core0_async_proc = NULL;
proc_t *core1_async_proc = NULL;
irq_t *__doorbell_irq = NULL;

typedef void (*rp2_multicore_entry_t)(void);

rp2_multicore_entry_t __core0_entry = NULL;
rp2_multicore_entry_t __core1_entry = NULL;

bool __core0_running = false;
bool __core1_running = false;

#define CORE_ENTRY_GET(n) \
    (n == 0 ? __core0_entry : \
    (n == 1 ? __core1_entry : NULL))

#define CORE_ENTRY_SET(n, entry) \
    if (n == 0) { \
        __core0_entry = entry; \
    } else if (n == 1) { \
        __core1_entry = entry; \
    } else { \
        raise_error_msgf("invalid core number %i", n); \
    }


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


#define CORE_RUNNING_GET(n) \
    (ASYNC_PROC_GET(n) != NULL || \
    (n == 0 ? __core0_running : \
    (n == 1 ? __core1_running : false)))

#define CORE_RUNNING_SET(n, running) \
    if (n == 0) { \
        __core0_running = running; \
    } else if (n == 1) { \
        __core1_running = running; \
    } else { \
        raise_error_msgf("invalid core number %i", n); \
    }


code_t rp2_initialize_core0() {

}

static bool __wait_async() {
    inst_num_t core_num = get_core_num();
    inst_num_t other_core_num = !core_num; // should only be 0 or 1
    // uint64_t timeout = time_convert(100, TIME_PREC_MS, TIME_PREC_US);
    ticks_t start = hal_get_ticks();

    debug("core%i awaiting ready flag...", core_num);
    uint32_t sync = multicore_fifo_pop_blocking();
    if (sync != CORE_SYNC_FLAG) {
        error(CODE_INVALID_DATA, "CORE%i: invalid flag from core%i: %i", core_num, other_core_num, sync);
        return false;
    } else {
        // debug("core%i received ready flag", core_num);
        ticks_t end = hal_get_ticks();
        ticks_t elapsed = end - start;
        info("core%i ready flag received after %llu ticks", core_num, elapsed);
        return true;
    }

    

    // uint32_t sync;
    // if (multicore_fifo_pop_timeout_us(timeout, &sync)) {
    //     if (sync != CORE_SYNC_FLAG) {
    //         error(CODE_INVALID_DATA, "CORE%i: invalid flag from core%i: %i", core_num, other_core_num, sync);
    //         return false;
    //     } else {
    //         debug("core%i received ready flag", core_num);
    //         return true;
    //     }
    // } else {
    //     error(CODE_TIMEOUT, "CORE%i: timed out waiting for ready flag from core%i after %llu us", core_num, other_core_num, timeout);
    //     return false;
    // }
}

static void __ready_async() {
    inst_num_t core_num = get_core_num();
    debug("core%i sending ready flag...", core_num);
    multicore_fifo_push_blocking(CORE_SYNC_FLAG);
    debug("core%i ready flag sent", core_num);
}

// TODO: need to clean this up to separate procs from cpu_cores, they were previously
// treated as a singleton per core, but now we can have multiple procs per core
// and we need to handle that properly. This is a temporary solution to get async procs working.
static void __run_async_proc() {
    rp2_cpu_core_t *core = board_get_current_rp2_core(&BOARD_LOCAL);

    if (core == NULL) {
        error(CODE_NULL_REF, "hal_proc_run_async: core is NULL");
        return;
    }
    
    uint core_num = core->base->core_num;
    CORE_RUNNING_SET(core_num, true);

    // if (!multicore_lockout_victim_is_initialized(core_num)) {
    //     // TODO: assume core1 is always the lockout victim core?
    //     warn("initializing core%i as the lockout victim...", core_num);
    //     multicore_lockout_victim_init();
    //     core->is_deadlock_victim = true;
    // } else {
    //     error(CODE_INVALID_STATE, "core%i lockout victim is already initialized while launching it for the first time", core_num);
    // }

#if __RP2350__
    if (!rp2_cpu_doorbell_is_valid(core->doorbell_num)) {
        // if the doorbell is not valid, we need to claim it
        // this should only happen if the core was not initialized properly
        // or if the doorbell was released and not claimed again
        warn("hal_proc_run_async: core%i doorbell is invalid, claiming it now...", core_num);
        core->doorbell_num = multicore_doorbell_claim_unused(rp2_cpu_get_doorbell_mask(core), true);
        if (!rp2_cpu_doorbell_is_valid(core->doorbell_num)) {
            error(CODE_RESOURCE_UNAVAILABLE, "__run_async_proc: failed to claim doorbell for core%i", core_num);
            return;
        }
    }
#else
    // TODO: any other means of synchronization? why not using the multicore fifo?
#endif
    
    // if (core->doorbell_num == RP2_DOORBELL_NUM_INVALID) {
    //     // claim the doorbell for this core
    //     core->doorbell_num = multicore_doorbell_claim_unused(0b10, true);
    //     if (!rp2_cpu_doorbell_is_valid(core->doorbell_num)) {
    //         error(CODE_RESOURCE_UNAVAILABLE, "hal_proc_run_async: failed to claim doorbell for core%i", core_num);
    //         return;
    //     }
    // } else {
    //     warn("hal_proc_run_async: core%i doorbell is already claimed: %i", core_num, core->doorbell_num);
    // }

    proc_t *proc = ASYNC_PROC;

    // sleep_ms(100);
    // __ready_async();
    // sleep_ms(100); // give the other core time to initialize
    // __wait_async();

    rp2_cpu_core_t *core0 = board_get_other_rp2_core();

    if (core0 == NULL) {
        error(CODE_NULL_REF, "__run_async_proc: board_get_other_rp2_core() returned NULL");
    } else {
#if __RP2350__
        // attempt to inform core0 that we have launched successfully
        if (rp2_cpu_doorbell_is_valid(core0->doorbell_num)) {
            int irq_num = DOORBELL_IRQ_NUM(core0->doorbell_num);
            irq_t *irq = board_get_irq(&BOARD_LOCAL, irq_num);
            
        }
#else
        // TODO: any other means of synchronization? why not using the multicore fifo?
#endif
    }

#if OS_CAPS(SYS_SCHEDULER)
    sys_scheduler_t *sched = sys_scheduler_find_by_core_num(core_num);
        
    if (sched != NULL) {
        if (sched->status < SYS_SCHEDULER_STATUS_IDLE) {
            try(sys_scheduler_start(sched));
        } else {
            // should not reach here, this should only be run by the first proc added
            // to the core, so the scheduler should not be running yet
            error(CODE_INVALID_STATE, "scheduler %p is already running on core%i, status=%i", sched, core_num, sched->status);
        }
    } else {
        if (proc != NULL) {
            error(CODE_NULL_REF, "core %i has no scheduler and will run proc %x synchronously", core_num, proc->id);
            proc_monitor(proc);
        } else {
            error(CODE_NULL_REF, "core %i has no scheduler and no proc to run", core_num);
        }
    }
#else
    proc_t *proc = ASYNC_PROC;
    if (proc != NULL) {
        ASYNC_PROC_SET(proc->cpu_core->id, NULL);
        debug("running async proc %x on core%i...", proc->id, get_core_num());
        proc_monitor(proc);
    } else {
        error(CODE_NULL_REF, "no async proc to run on core%i", get_core_num());
    }
#endif
}

code_t hal_proc_run_async(proc_t *proc) {
    validatecs(proc != NULL, CODE_NULL_REF, "hal_proc_run_async: proc is NULL");

    if (proc->status > PROC_STATUS_READY) {
        return error(CODE_INVALID_STATE, "proc %x is already running with status: %i", proc->id, proc->status);
    }

    rp2_cpu_core_t *rp2_core = board_get_rp2_core(proc->cpu_core->id);
    if (rp2_core == NULL) {
        error(CODE_NULL_REF, "hal_proc_run_async: failed to get rp2 core for proc %x", proc->id);
        return CODE_NULL_REF;
    }

    if (proc->cpu_core->id == 0) {
        // core 0 procs run within the main loop, no need to launch any cores
        // we shouldn't reach here since io/proc.c should handle this scenario.
        // if the scheduler is running, the proc will be added to the core's proc list
        // and not reach here. if not, then we can't run any other proc on core 0, so
        // we fail here in case we ever reach this point.
        return error(CODE_INVALID_ACTION, "hal_proc_run_async: proc %x cannot run on core 0, it is reserved for the main OS loop", proc->id);
    } else if (proc->cpu_core->id == 1) {
#if OS_CAPS(SYS_SCHEDULER)
        // if the scheduler is enabled, we can run the proc on core 1
        // we need to check and see if the scheduler/core is already running, and if so
        // the outer scope should have already handled this, so we fail 
        sys_scheduler_t *sched = sys_scheduler_find_by_core(proc->cpu_core);
        
        if (sched == NULL) {
            return error(CODE_NULL_REF, "hal_proc_run_async: proc %x has no scheduler assigned", proc->id);
        }
        
        // debug("adding proc %x to core%i, scheduler %d", proc->id, proc->cpu_core->id, sched->id);
        // try_fail(cpu_core_add_proc(proc->cpu_core, proc));

        // proc should already be added to the cpu_core procs list by the outer scope, so here we only need to
        // determine if we need to start the scheduler on the second core. if not, we should be done

        if (sys_scheduler_is_running(sched)) {
            if (!CORE_RUNNING_GET(proc->cpu_core->id)) {
                // if the scheduler is running, the core should be too so something is wrong
                error(CODE_INVALID_STATE, "hal_proc_run_async: core %i is not running but sys_scheduler is in a running state", proc->cpu_core->id);
                // attempt to recover by launching the core
                ASYNC_PROC_SET(proc->cpu_core->id, proc);
                multicore_launch_core1(__run_async_proc);
            } else {
                // if the core is already running, we can just add the proc to the list
                info("hal_proc_run_async: added proc %x to core%i, scheduler already running", proc->id, proc->cpu_core->id);
                // error(CODE_INVALID_STATE, "hal_proc_run_async: scheduler and proc %x is already running on core%i and should not have reached here.", proc->id, proc->cpu_core->id);
            }
        } else {
            proc_t *existing = ASYNC_PROC_GET(proc->cpu_core->id);
            if (existing != NULL) {
                error(CODE_INVALID_STATE, "hal_proc_run_async: proc %x is already set on core%i but sys_scheduler is not running. attempting to start it now.", existing->id, proc->cpu_core->id);
            }

            ASYNC_PROC_SET(proc->cpu_core->id, proc);
            multicore_launch_core1(__run_async_proc);
        }

        // if we reach here, we should have just launched the core and should be receiving the ready flag
        // TODO: this should be handled by the scheduler in a polling manner so we don't end up
        // blocking here waiting for the core to be ready
#if CFG_SYS_PROC_VERIFY_MULTICORE_LAUNCH
        if (rp2_cpu_doorbell_is_valid(rp2_core->doorbell_num)) {
            
        }
        sleep_ms(100);
        if (__wait_async()) {
            sleep_ms(100);
            __ready_async();
        } else {
            error(CODE_TIMEOUT, "hal_proc_run_async: timed out waiting for core %i to be ready", proc->cpu_core->id);
        }
#endif

        return CODE_SUCCESS;
#else
        // if the scheduler is not enabled, we can only run one other proc on core1, so 
        // ensure that the core is not already running a proc or anything else, and if it 
        // is available, queue up the proc to run on core1
        proc_t *existing = ASYNC_PROC_GET(proc->cpu_core->id);
        
        if (CORE_RUNNING_GET(proc->cpu_core->id)) {
            if (existing != NULL) {
                return error(CODE_INVALID_STATE, "hal_proc_run_async: core %i is already running async proc: %x", proc->cpu_core->id, existing->id);
            } else {
                return error(CODE_INVALID_STATE, "hal_proc_run_async: core %i is already running but has no proc assigned", proc->cpu_core->id);
            }
        } else {
            debug("hal_proc_run_async: launching core%i with proc %x", proc->cpu_core->id, proc->id);
            ASYNC_PROC_SET(proc->cpu_core->id, proc);
            multicore_launch_core1(__run_async_proc);
            return CODE_SUCCESS;
        }
#endif
    } else {
        return error(CODE_INVALID_ACTION, "hal_proc_run_async: invalid core number %i", proc->cpu_core->id);
    }
}

#endif