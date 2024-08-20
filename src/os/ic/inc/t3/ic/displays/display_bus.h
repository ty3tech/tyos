#pragma once


#include "t3/ic/displays/core.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"


typedef enum {
    DISPLAY_BUS_INTERFACE_SPI4,
    DISPLAY_BUS_INTERFACE_SPI3,
    DISPLAY_BUS_INTERFACE_I2C,
    DISPLAY_BUS_INTERFACE_I2C_HS,
    DISPLAY_BUS_INTERFACE_CUSTOM
} display_bus_interface_t;



typedef struct {
    display_bus_interface_t interface;
    void *impl;
    io_pin_t *dc;
    io_pin_t *rst;
    bool cmd_mode;
    bool cs_mode;
    bool rst_mode;
} display_bus_t;


void display_bus_init(display_bus_t *self, display_bus_interface_t interface, void *impl, io_pin_t *dc, io_pin_t *rst);
code_t display_bus_write_cmd(display_bus_t *self, void *cmd, len_t len);
code_t display_bus_write_data(display_bus_t *self, void *data, len_t len);
void display_bus_select(display_bus_t *self, bool selected);
void display_bus_data_mode(display_bus_t *self);
void display_bus_cmd_mode(display_bus_t *self);
code_t display_bus_reset(display_bus_t *self);

