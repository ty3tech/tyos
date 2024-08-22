// https://github.com/afiskon/stm32-ssd1306/tree/master
// supports I2C and 4-wire SPI. 
// It also works with SH1106, SH1107 and SSD1309 which are compatible with ssd1309

#pragma once


#include "t3/ic/displays/display.h"


#define SSD1309_DRIVER_WIDTH 128
#define SSD1309_DRIVER_HEIGHT 64


typedef struct {
    display_t base;

} ssd1309_t;


void ssd1309_init(ssd1309_t *self, display_dim_t width, display_dim_t height, display_bus_interface_t bus_interface, void *bus_impl, 
    io_pin_t *dc, io_pin_t *rst);