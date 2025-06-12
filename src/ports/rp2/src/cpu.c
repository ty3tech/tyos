#include "t3/rp2/core.h"
#include "t3/hal/cpu.h"
#include "t3/sys/proc.h"
#include "pico/multicore.h"



inst_num_t hal_cpu_get_core_num() {
    return get_core_num();
}

cpu_id_t hal_cpu_get_id() {
    return 0;
}

void rp2_cpu_core1_reset() {
    multicore_fifo_clear_irq(); 
    multicore_fifo_drain();
    sleep_ms(100);
    multicore_reset_core1();
    sleep_ms(100);
}

code_t hal_cpu_core_empty(cpu_core_t *core) {
    if (core->id == 1) {
        rp2_cpu_core1_reset();
    } else if (core->id == 0) {
        // core0 should never really be empty...
        error(CODE_INVALID_STATE, "core0 should never be empty");
    } else {
        error(CODE_INVALID_PARAM, "invalid core number: %i", core->id);
    }
    return CODE_SUCCESS;
}

