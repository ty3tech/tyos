#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/uart.h"
#include "t3/hal/board.h"


typedef struct __board board_t;


void board_init(board_t *board);
void board_print_size();