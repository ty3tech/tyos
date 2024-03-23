#pragma once

#include "t3/core.h"
#include "t3/io.h"


typedef struct {
    board_t base;
    io_pin_t gp0;
    io_pin_t gp1;
    io_pin_t gp2;
    io_pin_t gp3;
    io_pin_t gp4;
    io_pin_t gp5;
    io_pin_t gp6;
    io_pin_t gp7;
    io_pin_t gp8;
    io_pin_t gp9;
    io_pin_t gp10;
    io_pin_t gp11;
    io_pin_t gp12;
    io_pin_t gp13;
    io_pin_t gp14;
    io_pin_t gp15;
    io_pin_t gp16;
    io_pin_t gp17;
    io_pin_t gp18;
    io_pin_t gp19;
    io_pin_t gp20;
    io_pin_t gp21;
    io_pin_t gp22;
    io_pin_t gp23;
    io_pin_t gp24;
    io_pin_t gp25;
    io_pin_t gp26;
    io_pin_t gp27;
    io_pin_t gp28;
    input_adc_t adc0;
    input_adc_t adc1;
    input_adc_t adc2;
    input_adc_t adc3;
} pico_board_t;


void pico_board_init(pico_board_t *self);