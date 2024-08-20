// https://github.com/afiskon/stm32-ssd1306/tree/master
// supports I2C and 4-wire SPI. 
// It also works with SH1106, SH1107 and SSD1309 which are compatible with SSD1306

#pragma once


#include "t3/ic/displays/display.h"


typedef struct {
    display_t base;

} ssd1306_t;


void ssd1306_init(ssd1306_t *self, stream_t *io, io_pin_t *dc, io_pin_t *cs, io_pin_t *rst, io_pin_t *backlight);