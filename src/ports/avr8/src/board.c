#include "t3/avr/board.h"
#include "t3/core/log.h"


void hal_board_init(board_t *self) {
    avr_board_init((avr_board_t *)self->impl);
}

struct __io_pin *hal_board_init_io_pin(struct __board *self, struct __io_pin *pin, pin_number_t pin_num, bool active_high) {
    pin->parent = self;
    io_pin_init(pin, self, pin_num, active_high);
    hal_io_pin_init(pin_num);
    return pin;
}