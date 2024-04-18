#pragma once

#include "t3/pico/core.h"
#include "t3/hal/io.h"
#include "t3/hal/board.h"


typedef struct {
    struct __board base;
    // struct __io_pin gp0;
    // struct __io_pin gp1;
    // struct __io_pin gp2;
    // struct __io_pin gp3;
    // struct __io_pin gp4;
    // struct __io_pin gp5;
    // struct __io_pin gp6;
    // struct __io_pin gp7;
    // struct __io_pin gp8;
    // struct __io_pin gp9;
    // struct __io_pin gp10;
    // struct __io_pin gp11;
    // struct __io_pin gp12;
    // struct __io_pin gp13;
    // struct __io_pin gp14;
    // struct __io_pin gp15;
    // struct __io_pin gp16;
    // struct __io_pin gp17;
    // struct __io_pin gp18;
    // struct __io_pin gp19;
    // struct __io_pin gp20;
    // struct __io_pin gp21;
    // struct __io_pin gp22;
    // struct __io_pin gp23;
    // struct __io_pin gp24;
    // struct __io_pin gp25;
    // struct __io_pin gp26;
    // struct __io_pin gp27;
    // struct __io_pin gp28;
    // struct __input_adc adc0;
    // struct __input_adc adc1;
    // struct __input_adc adc2;
    // struct __input_adc adc3;
} pico_board_t;

extern pico_board_t board_inst;

void pico_board_init(pico_board_t *self);