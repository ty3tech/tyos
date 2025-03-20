#include "t3/rp2/proc.h"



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
        debug("running async proc %x on core%i...", proc->id, get_core_num());

        __ready_async();
        __wait_async();
        
        proc_monitor(proc);
        // code_t result = proc->entry();
        // proc->retval = result;
        // proc_exit(proc);
        // debug("async proc %x on core%i finished", proc->id, get_core_num());
    } else {
        raise_error_msgf("no async proc to run on core%i", get_core_num());
    }
}


void rp2_async_proc_reset() {
    multicore_fifo_clear_irq(); 
    multicore_fifo_drain();
    sleep_ms(100);
    multicore_reset_core1();
    sleep_ms(100);
}

code_t hal_proc_run_async(proc_t *self) {
    if (get_core_num() > 0) {
        raise_error_msgf("run_async should only be called from core 0, not %i", get_core_num());
    } else if (self->cpu != 1) {
        raise_error_msgf("run_async should only be called with core 1, not %i", self->cpu);
    } else if (ASYNC_PROC_GET(self->cpu) != NULL) {
        raise_error_msgf("async proc %x is already running on core %i", ASYNC_PROC_GET(self->cpu)->id, self->cpu);
    } else {
        ASYNC_PROC_SET(self->cpu, self);

        // async_reset();

        debug("launching proc %x on core%i...", self->id, self->cpu);
        multicore_launch_core1(__run_async_proc);
        sleep_ms(100);

        if (__wait_async()) {
            __ready_async();
        }
    }
}

#endif