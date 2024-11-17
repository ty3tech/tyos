#include "t3/io/board.h"
#include "t3/rp2/board.h"
#include "t3/core/log.h"


pico_board_t board_inst;

#define init_pin(pin_num) \
    io_pin_init(&self->base.gpio[pin_num], self, pin_num, true); 
    // self->base.gpio[pin_num] = board_init_io_pin(&self->base, &self->gp##pin_num, pin_num, true); \
    // sleep_us(100);  // necessary?\

board_t *hal_board_create() {
    pico_board_init(&board_inst);
    return &board_inst.base;
}

// io_pin_t *hal_board_get_pin(board_t *self, pin_number_t pin_num) {
//     return &self->gpio[pin_num];
// }

// uart_t *hal_board_get_uart(board_t *self, inst_num_t inst_num) {
//     return &self->uart[inst_num];
// }

void pico_board_init(pico_board_t *self) {
    board_init(&self->base, true);
    
    // uart_set_fifo_enabled(uart1, true);

    // sleep_ms(100);
}
