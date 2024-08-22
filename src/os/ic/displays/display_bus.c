#include "t3/ic/displays/display_bus.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"


void __display_bus_init_spi4(display_bus_t *self) {
    spi_t *spi = (spi_t *)self->impl;
    
    // TODO: probably should be defined per display? 
    // find a reasonable upper limit
    spi->config.baudrate = 40000000; // 1Mhz
    spi->config.phase = SPI_PHASE_0;
    spi->config.polarity = SPI_POLARITY_0;
    spi_configure(spi);
}

void display_bus_init(display_bus_t *self, display_bus_interface_t interface, void *impl, io_pin_t *dc, io_pin_t *rst) {
    self->interface = interface;
    self->impl = impl;
    self->dc = dc;
    self->rst = rst;

    if (dc != NULL) {
        io_pin_set_function(self->dc->pin_num, IO_PIN_FUNC_GPIO);
        dc->value.set(self->dc, self->cmd_mode);
    }

    if (rst != NULL) {
        io_pin_set_function(self->rst->pin_num, IO_PIN_FUNC_GPIO);
        io_pin_set_pull(self->rst, self->rst_mode ? IO_PULL_DOWN : IO_PULL_UP);
        self->rst->value.set(self->rst, self->rst_mode);
    }

    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
        __display_bus_init_spi4(self);
    }
}

void display_bus_select(display_bus_t *self, bool selected) {
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
        self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        spi_t *spi = (spi_t *)self->impl;
        spi->cs->value.set(spi->cs, selected ? self->cs_mode : !self->cs_mode);
    }
}

void display_bus_data_mode(display_bus_t *self) {
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
        self->dc->value.set(self->dc, !self->cmd_mode);
    }
}

void display_bus_cmd_mode(display_bus_t *self) {
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
        self->dc->value.set(self->dc, self->cmd_mode);
    }
}

static void __display_bus_write_bytes(display_bus_t *self, void *data, len_t len) {
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
        self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        spi_t *spi = (spi_t *)self->impl;
        stream_write(&spi->stream, data, len);
    }
}

code_t display_bus_write_cmd(display_bus_t *self, void *cmd, len_t len) {
    display_bus_cmd_mode(self);

    if (cmd != NULL && len > 0) {
        display_bus_select(self, true);
        __display_bus_write_bytes(self, cmd, len);
        display_bus_select(self, false);
    }
}

code_t display_bus_write_data(display_bus_t *self, void *data, len_t len) {
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
        display_bus_data_mode(self);

        if (data != NULL && len > 0) {
            display_bus_select(self, true);
            __display_bus_write_bytes(self, data, len);
            display_bus_select(self, false);
        }
    }
}

code_t display_bus_reset(display_bus_t *self) {
    if (self->rst == NULL) {
        return CODE_UNIMPLEMENTED;
    }

    // TODO: make this more configurable? maybe a reset sequence? 
    self->rst->value.set(self->rst, !self->rst_mode);
    sleep_ms(200);
    self->rst->value.set(self->rst, self->rst_mode);
    sleep_ms(200);
    self->rst->value.set(self->rst, !self->rst_mode);
    sleep_ms(200);

    return CODE_SUCCESS;
}