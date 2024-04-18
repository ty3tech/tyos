#pragma once

#include "t3/sys/modules.h"
#include "t3/io/board.h"


typedef struct {
    module_t base;
    board_t *board;
    io_pin_t *blink_pin;
} blinky_t;

extern blinky_t mod_inst;