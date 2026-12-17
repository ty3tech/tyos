#include "t3/rp2/core.h"
#include "t3/rp2/cpu.h"
#include "t3/hal/cpu.h"
#include "t3/sys/proc.h"
#include "t3/sys/kernel.h"
#include "t3/io/board.h"
#include "t3/rp2/board.h"
#include "pico/multicore.h"


#if OS_CAPS(IO_CPU)


typedef enum {
    MULTICORE_SIGNAL_NONE = (uint32_t)0,
    MULTICORE_SIGNAL_READY = (uint32_t)951,
    MULTICORE_SIGNAL_FAILURE = (uint32_t)952,
    MULTICORE_SIGNAL_EXIT = (uint32_t)953,
} multicore_signal_t;


#define CORE_VAR_SET(_core_num, _var, _value) board_inst.rp2_cores[_core_num].state._var = _value
#define CORE_VAR_GET(_core_num, _var) board_inst.rp2_cores[_core_num].state._var

#define CORE_ENTRY_GET(n) CORE_VAR_GET(n, entry)
#define CORE_ENTRY_SET(n, _entry) CORE_VAR_SET(n, entry, _entry)
#define CORE_RUNNING_GET(_n) CORE_VAR_GET(_n, is_running)
#define CORE_RUNNING_SET(_n, _running) CORE_VAR_SET(_n, is_running, _running)
#define CORE0_SIO_IRQ (board_inst.rp2_cores[0].state.sio_irq)
#define CORE1_SIO_IRQ (board_inst.rp2_cores[1].state.sio_irq)
#define CORE_SIO_IRQ(_n) (board_inst.rp2_cores[_n].state.sio_irq)

// irq number of the SIO fifo line for a core: one line per core on rp2040, one shared
// line (banked per core in the NVIC) on rp2350
#if __RP2040__
#define RP2_SIO_IRQ_NUM(_n) ((_n) == 0 ? SIO_IRQ_PROC0 : SIO_IRQ_PROC1)
#else
#define RP2_SIO_IRQ_NUM(_n) SIO_IRQ_FIFO
#endif

#define RP2_DOORBELL_NUM_INVALID -1

static void __core0_sio_irq_handler() {
    while (multicore_fifo_rvalid()) {
        info("entered core0 sio irq handler");
        uint32_t signal = multicore_fifo_pop_blocking();

        info("core0 received signal: %i", signal);
    }
}

static void __core1_sio_irq_handler() {
    while (multicore_fifo_rvalid()) {
        info("entered core1 sio irq handler");
        uint32_t signal = multicore_fifo_pop_blocking();

        info("core1 received signal: %i", signal);
    }
}


/**
 * make the core this runs on a lockout victim. this takes over the SIO fifo interrupt of
 * the core: the sdk's handler pops every word from the fifo and drops what is not a
 * lockout request. so a core that is a victim can't also receive tyos signals over the
 * fifo by interrupt (__core0_sio_irq_handler / __core1_sio_irq_handler).
 */
static void __lockout_victim_init(rp2_cpu_core_t *rp2_core) {
    multicore_lockout_victim_init();
    rp2_core->is_deadlock_victim = true;
}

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

    // Lockout: a core that is a lockout victim can be parked in ram by the other core
    // (multicore_lockout_start_*), which flash program/erase needs (see flash.c).
    // multicore_lockout_victim_init registers the core it is CALLED ON, so it can only be
    // called here for the core this code runs on (core 0, at board init). core 1
    // registers itself in __multicore_entry.
    if (core->core_num == get_core_num()) {
        __lockout_victim_init(rp2_core);
    }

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

void rp2_cpu_init() {
    rp2_cpu_core1_reset();
    // the SIO (inter-core fifo) irq line of each core. these must be looked up by irq
    // number: IRQ_TYPE_GPIO with a sub instance is the IO_BANK0 line for that *pin*, and
    // enabling it from core 1 turned on edge interrupts for GPIO1 (uart0 rx) on core 1.
    board_inst.rp2_cores[0].state.sio_irq = board_get_irq(&BOARD_LOCAL, RP2_SIO_IRQ_NUM(0));
    irq_set_handler(board_inst.rp2_cores[0].state.sio_irq, __core0_sio_irq_handler);
    board_inst.rp2_cores[1].state.sio_irq = board_get_irq(&BOARD_LOCAL, RP2_SIO_IRQ_NUM(1));
#if __RP2040__
    // rp2350 has one fifo line for both cores, so there is one irq_t and one handler slot.
    // core 1 sets its own handler when it starts (__multicore_entry).
    irq_set_handler(board_inst.rp2_cores[1].state.sio_irq, __core1_sio_irq_handler);
#endif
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


static code_t __multicore_signal_await(inst_num_t from_core_num, multicore_signal_t await_flag, ticks_t timeout) {
    validatecsf(from_core_num < BOARD_CPU_CORE_COUNT, CODE_INVALID_INST, "__multicore_signal_await: invalid from_core_num: %i", from_core_num);
    inst_num_t core_num = get_core_num();
    validatecsf(from_core_num != core_num, CODE_INVALID_INST, "__multicore_signal_await: from_core_num cannot be the same as current core_num: %i", from_core_num);
    
    ticks_t start = hal_get_ticks();

    debug("core%i awaiting ready flag from core%i...", core_num, from_core_num);

    if (timeout > 0) {
        uint32_t received_flag;
        if (multicore_fifo_pop_timeout_us(time_convert(timeout, TIME_PREC_TICKS, TIME_PREC_US), &received_flag)) {
            if (received_flag != await_flag) {
                return error(CODE_INVALID_DATA, "CORE%i: invalid flag from core%i: %i", core_num, from_core_num, received_flag);
            } else {
                debug("core%i received ready flag", core_num);
                return CODE_SUCCESS;
            }
        } else {
            return error(CODE_TIMEOUT, "CORE%i: timed out waiting for ready flag from core%i after %llu us", core_num, from_core_num, timeout);
        }
    } else {
        uint32_t received_flag = multicore_fifo_pop_blocking();
        if (received_flag != await_flag) {
            return error(CODE_INVALID_DATA, "CORE%i: invalid flag from core%i: %i", core_num, from_core_num, received_flag);
        } else {
            // debug("core%i received ready flag", core_num);
            ticks_t end = hal_get_ticks();
            ticks_t elapsed = end - start;
            info("core%i ready flag received after %llu ticks", core_num, elapsed);
            return CODE_SUCCESS;
        }
    }
}

static void __multicore_signal_send(multicore_signal_t flag) {
#if OS_CAPS(SYS_DOORBELL)
    // TODO: signal failure via doorbell if supported
#else
    inst_num_t core_num = get_core_num();
    info("core%i sending flag %i...", core_num, flag);
    multicore_fifo_push_blocking(flag);
    debug("core%i flag %i sent", core_num, flag);
#endif
}

static void __multicore_exit(multicore_signal_t exit_flag) {
    inst_num_t core_num = get_core_num();
    info("core%i exiting...", core_num);
    __multicore_signal_send(MULTICORE_SIGNAL_EXIT);
    if (exit_flag != MULTICORE_SIGNAL_NONE) {
        __multicore_signal_send(exit_flag);
    }
    CORE_RUNNING_SET(core_num, false);
    CORE_ENTRY_SET(core_num, NULL);
    CORE_VAR_SET(core_num, await_ready_timeout, 0);
}

static void __multicore_entry() {
    multicore_fifo_clear_irq();

    rp2_cpu_core_t *core = board_get_current_rp2_core(&BOARD_LOCAL);

    if (core == NULL) {
        error(CODE_NULL_REF, "hal_proc_run_async: core is NULL");
        return;
    }

    info("__multicore_entry core%i is starting", core->base->core_num);

#if __RP2040__
    irq_t *irq = board_get_irq(sys.board, SIO_IRQ_PROC1);
#elif __RP2350__
    irq_t *irq = board_get_irq(sys.board, SIO_IRQ_FIFO);
#else
#error "Unsupported RP2 platform"
#endif

    if (irq == NULL) {
        error(CODE_NULL_REF, "hal_proc_run_async: irq is NULL");
    }
    // the fifo interrupt of this core belongs to the lockout handler from here on, so the
    // other core can park this one while it programs or erases flash. it replaces
    // irq_enable_handler(irq, __core1_sio_irq_handler), which only logged what arrived.
    __lockout_victim_init(core);
    
    uint core_num = core->base->core_num;

    void *entry_args = CORE_VAR_GET(core_num, entry_args);
    ticks_t await_ready_timeout = CORE_VAR_GET(core_num, await_ready_timeout);

    CORE_RUNNING_SET(core_num, true);
    
    cpu_core_entry_t entry_func = CORE_ENTRY_GET(core_num);
    if (entry_func == NULL) {
        error(CODE_NULL_REF, "hal_cpu_core_run: entry_func is NULL for core%i", core_num);
        __multicore_exit(MULTICORE_SIGNAL_FAILURE);
        return;
    }
    
    if (await_ready_timeout > 0) {
        __multicore_signal_send(MULTICORE_SIGNAL_READY);
        if_not_try(__multicore_signal_await(0, MULTICORE_SIGNAL_READY, await_ready_timeout)) {
            error(CODE_INVALID_STATE, "__multicore_entry: core%i failed to receive ready signal from core0", core_num);
            __multicore_exit(MULTICORE_SIGNAL_FAILURE);
            return;
        }
    }
    
    info("core%i starting entry function %p...", core_num, entry_func);
    core->base->result = entry_func(entry_args);

    __multicore_exit(MULTICORE_SIGNAL_NONE);
}



code_t hal_cpu_core_run(inst_num_t core_num, cpu_core_entry_t entry_func, bool force, ticks_t await_ready_timeout, void *entry_args) {
    validatecsf(core_num == 1, CODE_INVALID_INST, "can only run multicore code on core 1, got: %d", core_num);
    validatec(entry_func != NULL, CODE_NULL_REF);
    
    if (CORE_RUNNING_GET(core_num)) {
        if (!force) {
            return error(CODE_ALREADY_CLAIMED, "core %d is already running and force flag was not set", core_num);
        }
    }

    CORE_VAR_SET(core_num, await_ready_timeout, await_ready_timeout);
    CORE_VAR_SET(core_num, entry_args, entry_args);

    if (CORE0_SIO_IRQ->enabled) {
        try(irq_disable(CORE0_SIO_IRQ));
    }
    if (CORE_SIO_IRQ(core_num)->enabled) {
        try(irq_disable(CORE_SIO_IRQ(core_num)));
    }
    
    rp2_cpu_core1_reset();
    CORE_ENTRY_SET(core_num, entry_func);
    multicore_launch_core1(__multicore_entry);

    // wait_ticks(100); // give core1 some time to start up
    
    if (await_ready_timeout > 0) {
        try(irq_enable(CORE0_SIO_IRQ));
        
        ticks_t start = hal_get_ticks();
        while (!CORE_RUNNING_GET(core_num)) {
            // wait for core to start running
            // could also use multicore_fifo_rvalid() to check for messages
            // but this is simpler for now
            sleep_ms(1);

            if (await_ready_timeout > 0 && (hal_get_ticks() - start) > await_ready_timeout) {
                return error(CODE_TIMEOUT, "timed out waiting for core%i to start after %llu ticks", core_num, await_ready_timeout);
            }
        }

        info("core%i has started", core_num);

        return CODE_SUCCESS;

        // code_t result = __multicore_signal_await(core_num, MULTICORE_SIGNAL_READY, await_timeout);
        // if (FAILURE) {
        //     CORE_RUNNING_SET(core_num, false);
        //     return result;
        // } else {
        //     __multicore_signal_send(MULTICORE_SIGNAL_READY);
        //     return CODE_SUCCESS;
        // }
    } else {
        return CODE_SUCCESS;
    }
}

#endif