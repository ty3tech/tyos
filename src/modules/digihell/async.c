#include "t3/modules/digihell/module.h"
#include "pico/multicore.h"

char *current_async_proc = NULL;

void timeout(char *type) {
    raise_error_msgf("CORE0: timeout %s", type);
}

void async_reset() {
    multicore_fifo_clear_irq(); 
    multicore_fifo_drain();
    sleep_ms(100);
    multicore_reset_core1();
    sleep_ms(100);
}

bool __wait_async() {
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

void __ready_async() {
    debug("core%i sending ready flag...", get_core_num());
    multicore_fifo_push_blocking(CORE_SYNC_FLAG);
    debug("core%i ready flag sent", get_core_num());
}

void run_async(char *proc_name, void (*proc)(void)) {
    if (get_core_num() > 0) {
        raise_error_msgf("run_async should only be called from core 0, not %i", get_core_num());
    } else if (current_async_proc != NULL) {
        raise_error_msgf("async proc %s is already running", current_async_proc);
    } else {
        current_async_proc = proc_name;

        async_reset();

        debug("launching proc %s on core1...", proc_name);
        multicore_launch_core1(proc);
        sleep_ms(100);

        if (__wait_async()) {
            __ready_async();
        }
    }
}

void exit_async(int retval) {
    if (current_async_proc == NULL) {
        raise_error_msg("no async proc running");
    } else {
        debug("async proc %s is exiting with code %i", current_async_proc, retval);
        core1_retval = retval;
        current_async_proc = NULL;
    }
}