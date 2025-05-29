#pragma once


#include "t3/rp2/core.h"
#include "t3/ic/displays/display_bus.h"


#if OS_CAPS(IC_DISPLAYS)
#if HAL_CAPS(PIO)

#include "t3/rp2/pio.h"

typedef struct {
    display_bus_custom_interface_t display_interface;
    pio_inst_t *pio_inst;
    uint offset;
    io_pin_t *sck;
    io_pin_t *mosi;
    float clk_div;
} rp2_pio_display_bus_interface_spi4_t;

code_t rp2_pio_display_bus_interface_spi4(rp2_pio_display_bus_interface_spi4_t *self, 
    io_pin_t *sck, io_pin_t *mosi, float clk_div);

#endif
#endif
