#include "t3/io/board.h"
#include "t3/rp2/board.h"
#include "t3/log.h"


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
    // self->base.io_pin_cnt = 28;
    // self->base.adc_pin_cnt = 4;
    // self->base.spi_bus_cnt = 2;
    // self->base.i2c_bus_cnt = 2;
    // self->base.gpio = talloc(sizeof(struct __io_pin*) * self->base.io_pin_cnt);
    // init_pin(2);
    // init_pin(3);
    // init_pin(4);
    // init_pin(5);
    // init_pin(6);
    // init_pin(7);
    // init_pin(8);
    // init_pin(9);
    // init_pin(10);
    // init_pin(11);
    // init_pin(12);
    // init_pin(13);
    // init_pin(14);
    // init_pin(15);
    // init_pin(16);
    // init_pin(17);
    // init_pin(18);
    // init_pin(19);
    // init_pin(20);
    // init_pin(21);
    // init_pin(22);
    // init_pin(23);
    // init_pin(24);
    // init_pin(25);
    // init_pin(26);
    // init_pin(27);
    // init_pin(28);
}