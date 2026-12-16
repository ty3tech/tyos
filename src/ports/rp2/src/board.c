#include "t3/io/board.h"
#include "t3/rp2/board.h"
#include "t3/rp2/cpu.h"
#include "t3/core/log.h"


#if OS_CAPS(IO_BOARD)

#if HAL_CAPS(PIO)
#include "t3/rp2/pio.h"
#endif


pico_board_t board_inst;

#define init_pin(pin_num) \
    io_pin_init(&self->base.gpio[pin_num], self, pin_num, true); 
    // self->base.gpio[pin_num] = board_init_io_pin(&self->base, &self->gp##pin_num, pin_num, true); \
    // sleep_us(100);  // necessary?\

// io_pin_t *hal_board_get_pin(board_t *self, pin_number_t pin_num) {
//     return &self->gpio[pin_num];
// }

// uart_t *hal_board_get_uart(board_t *self, inst_num_t inst_num) {
//     return &self->uart[inst_num];
// }

static code_t __pico_board_init(pico_board_t *self) {
#if HAL_CAPS(PIO)
    pio_ctrl_init(&self->pio);
#endif
    
    uart_set_fifo_enabled(uart0, true);
    uart_set_fifo_enabled(uart1, true);

#ifndef DEBUG
    // TODO: if in RELEASE mode, assume most power on cycles are a cold start from power off
    // and not a warm start from a reset. so, give everything a little time to settle and 
    // stabilize before we start doing too much with the hardware?
    // sleep_ms(100);
#endif

    code_t result = board_init(self->base, true);

#if OS_CAPS(IO_CPU)
    // must call rp2_cpu_init after board_init to ensure the board and its cpus/irqs are initialized first
    rp2_cpu_init();
#endif
    
    return result;
}

code_t hal_board_init(board_t *self) {
    board_inst.base = self;
    self->impl = &board_inst;
    debug("initializing rp2 board");
    return __pico_board_init(&board_inst);
}

#if HAL_CAPS(PIO)

code_t board_get_pio_inst(board_t *board, inst_num_t pio_inst_num, inst_num_t sm_inst_num, pio_inst_t *out_pio_inst) {
    pico_board_t *self = board->impl;
    inst_num_t i = (pio_inst_num * NUM_PIO_STATE_MACHINES) + sm_inst_num;
    validate(i < NUM_PIO_INSTANCES);
    
    out_pio_inst = &self->pio.instances[i];
    return CODE_SUCCESS;
}

code_t board_claim_pio_inst(board_t *board, inst_num_t pio_inst_num, inst_num_t sm_inst_num, pio_inst_t *out_pio_inst) {
    pico_board_t *self = board->impl;
    inst_num_t i = (pio_inst_num * NUM_PIO_STATE_MACHINES) + sm_inst_num;
    validate(i < NUM_PIO_INSTANCES);

    code_t result = hw_claims_request(&self->pio.claims, i);

    if (SUCCESS) {
        out_pio_inst = &self->pio.instances[i];
    }

    return result;
}

code_t board_claim_available_pio_inst(board_t *board, pio_inst_t **out_pio_inst) {
    pico_board_t *self = board->impl;
    inst_num_t inst_num;
    code_t result = hw_claims_request_any(&self->pio.claims, &inst_num);

    if (SUCCESS) {
        *out_pio_inst = &self->pio.instances[inst_num];
    }

    return result;
}

code_t board_release_pio_inst(board_t *board, pio_inst_t *pio_inst) {
    pico_board_t *self = board->impl;
    inst_num_t i = (pio_inst->pio_inst_num * NUM_PIO_STATE_MACHINES) + pio_inst->sm_inst_num;
    validate(i < NUM_PIO_INSTANCES);

    return hw_claims_release(&self->pio.claims, i);
}

#endif

#if OS_CAPS(IO_CPU)
rp2_cpu_core_t *board_get_rp2_core(inst_num_t core_num) {
    return &board_inst.rp2_cores[core_num];
}

rp2_cpu_core_t *board_get_current_rp2_core() {
    return board_get_rp2_core(get_core_num());
}

rp2_cpu_core_t *board_get_other_rp2_core() {
    return board_get_rp2_core(get_other_core_num());
}
#endif

// HW_DEVICE_TYPE_RAM,
// HW_DEVICE_TYPE_GPIO,
// HW_DEVICE_TYPE_PWM,
// HW_DEVICE_TYPE_ADC,
// HW_DEVICE_TYPE_DAC,
// HW_DEVICE_TYPE_SPI,
// HW_DEVICE_TYPE_I2C,
// HW_DEVICE_TYPE_UART,
// HW_DEVICE_TYPE_DMA,
// HW_DEVICE_TYPE_IRQ,
// HW_DEVICE_TYPE_STORAGE,
// HW_DEVICE_TYPE_CUSTOM,



#endif

