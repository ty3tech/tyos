#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
// #include "t3/io/uart.h"
#include "t3/hal/board.h"


typedef struct __board board_t;


void board_init(board_t *board);
io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);
void board_print_size();
