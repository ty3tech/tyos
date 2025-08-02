#include "t3/rp2/core.h"
#include "t3/rp2/cpu.h"
#include "t3/hal/cpu.h"
#include "t3/sys/proc.h"
#include "t3/io/board.h"
#include "t3/rp2/board.h"
#include "pico/multicore.h"


#if OS_CAPS(IO_CPU)

inst_num_t get_other_core_num() {
    inst_num_t core_num = get_core_num();
    // assuming only two cores, so get_core_num() will return 0 or 1, simply reverse it
    return !core_num; 
}

code_t hal_cpu_core_init(cpu_core_t *core) {
    validatec(core != NULL, CODE_NULL_REF);
    validate(core->core_num >= 0 && core->core_num < BOARD_CPU_CORE_COUNT);

    rp2_cpu_core_t *rp2_core = board_get_rp2_core(core->core_num);
    if (rp2_core == NULL) {
        return error(CODE_NULL_REF, "hal_cpu_core_init: rp2_core %i is NULL", core->core_num);
    }
    rp2_core->base = core;
    rp2_core->is_deadlock_victim = false;
    core->impl = rp2_core;

#if __RP2350__
    rp2_core->doorbell_num = RP2_DOORBELL_NUM_INVALID;
    rp2_core->doorbell_num = multicore_doorbell_claim_unused(rp2_cpu_get_doorbell_mask(rp2_core), false);

    if (!rp2_cpu_doorbell_is_valid(rp2_core->doorbell_num)) {
        error(CODE_RESOURCE_UNAVAILABLE, "hal_cpu_core_init: failed to claim doorbell for core%i", core->core_num);
    }
#endif

#ifdef CFG_RP2_CPU_CORE_DEADLOCK_VICTIM
    if (CFG_RP2_CPU_CORE_DEADLOCK_VICTIM == core->core_num) {
        do {
            for (uint8_t i = 0; i < BOARD_CPU_CORE_COUNT; i++) {
                if (i != core->core_num && multicore_lockout_victim_is_initialized(i)) {
                    warn("hal_cpu_core_init: lockout victim is already set to core%i while initializing core%i. can only change victim from core%i", i, core->core_num, i);
                    break;
                }
            }
            multicore_lockout_victim_init();
            rp2_core->is_deadlock_victim = true;
        } while (false);
    }
#endif

    return CODE_SUCCESS;
}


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

#if __RP2350__
bool rp2_core_has_doorbell(rp2_cpu_core_t *rp2_core) {
    return rp2_cpu_doorbell_is_valid(rp2_core->doorbell_num);
}

bool rp2_cpu_doorbell_is_valid(int doorbell_num) {
    return doorbell_num >= 0 && doorbell_num < NUM_DOORBELLS;
}

// doorbell masks: 
// 0b01: core 0, 
// 0b10: core 1, 
// 0b11 both core 0 and core 1
uint8_t rp2_cpu_get_doorbell_mask(rp2_cpu_core_t *rp2_core) {
    if (rp2_core == NULL) {
        error(CODE_NULL_REF, "rp2_cpu_get_doorbell_mask: rp2_core is NULL");
        return RP2_DOORBELL_NUM_INVALID;
    }

    return 1 << rp2_core->base->core_num;
}

code_t rp2_cpu_init_doorbell(rp2_cpu_core_t *rp2_core) {
    validatec(rp2_core != NULL, CODE_NULL_REF);
    
    if (rp2_core->doorbell_num == RP2_DOORBELL_NUM_INVALID) {
        rp2_core->doorbell_num = multicore_doorbell_claim_unused(rp2_cpu_get_doorbell_mask(rp2_core), true);
        if (!rp2_cpu_doorbell_is_valid(rp2_core->doorbell_num)) {
            return error(CODE_RESOURCE_UNAVAILABLE, "rp2_cpu_init_doorbell: failed to claim doorbell for core%i", rp2_core->base->core_num);
        }
    }

    inst_num_t irq_num = DOORBELL_IRQ_NUM(rp2_core->doorbell_num);
    irq_t *irq = board_get_irq(&BOARD_LOCAL, irq_num);

    

    return CODE_SUCCESS;
}
#endif

#endif