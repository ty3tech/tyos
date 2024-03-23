#include "t3/pico.h"
#include "t3/log.h"

#define init_pin(pin_num) \
    debug("initializing board_pin %i", pin_num); \
    self->base.gpio[pin_num] = board_init_io_pin(&self->base, &self->gp##pin_num, pin_num, true); \
    sleep_us(100); \

void pico_board_init(pico_board_t *self) {
    self->base.io_pin_cnt = 28;
    self->base.adc_pin_cnt = 4;
    self->base.spi_bus_cnt = 2;
    self->base.i2c_bus_cnt = 2;
    debug("allocating gpio space");
    self->base.gpio = talloc(sizeof(io_pin_t*) * self->base.io_pin_cnt);
    debug("initializing %i gpio pins", self->base.io_pin_cnt);
    // UART used for debug
    // init_pin(0);
    // init_pin(1);
    init_pin(2);
    init_pin(3);
    init_pin(4);
    init_pin(5);
    init_pin(6);
    init_pin(7);
    init_pin(8);
    init_pin(9);
    init_pin(10);
    init_pin(11);
    init_pin(12);
    init_pin(13);
    init_pin(14);
    init_pin(15);
    init_pin(16);
    init_pin(17);
    init_pin(18);
    init_pin(19);
    init_pin(20);
    init_pin(21);
    init_pin(22);
    init_pin(23);
    init_pin(24);
    init_pin(25);
    init_pin(26);
    init_pin(27);
    init_pin(28);
}