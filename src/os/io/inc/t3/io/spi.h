
#pragma once

#include "t3/core.h"
#include "t3/hal/spi.h"
#include "t3/io/pins.h"


#if OS_CAPS(IO_SPI)

typedef struct {
    serial_interface_t base;
    spi_mode_t mode;
    union {
        spi_slave_t *slave;
        spi_master_t *master;
    };
} spi_serial_interface_t;


//**** SPI_CONFIG ****//
void spi_default_config(serial_config_t *config);
void spi_validate_config(serial_config_t *config);


//**** SPI_DEVICE ****//
spi_device_t *spi_device_create(spi_bus_t *spi);
code_t spi_device_init(spi_device_t *device, spi_bus_t *spi);


//**** SPI_BUS ****//
// initializes the spi_bus without activating it for use
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num);
bool spi_bus_is_master(spi_bus_t *self);
bool spi_bus_is_slave(spi_bus_t *self);
// activate the spi instance using the system default pins if they are not already set
code_t spi_bus_activate_default(spi_bus_t *self);
code_t spi_bus_get_default_pins(spi_bus_t *self, io_pin_t **sck, io_pin_t **mosi, io_pin_t **miso, io_pin_t **cs);
code_t spi_bus_activate_master(spi_bus_t *self, spi_master_t *master, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso);
code_t spi_bus_activate_slave(spi_bus_t *self, spi_slave_t *slave, io_pin_t *sck, io_pin_t *mosi,
    io_pin_t *miso, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, serial_config_t *config);
int spi_bus_read_write(spi_bus_t *self, void *read_buf, void *write_buf, len_t len);
int spi_bus_write(spi_bus_t *self, void *buf, len_t len);
int spi_bus_write_byte(spi_bus_t *self, uint8_t byte);
int spi_bus_read(spi_bus_t *self, void *buf, len_t len);
code_t spi_bus_configure(spi_bus_t *self, serial_config_t *config);
void spi_bus_dispose(spi_bus_t *self);


/********* SPI_MASTER *********/
code_t spi_master_init(spi_master_t *self, spi_bus_t *bus, spi_device_t *device, char *name);
code_t spi_master_add_slave(spi_master_t *self, spi_slave_t *slave);
code_t spi_master_remove_slave(spi_master_t *self, spi_slave_t *slave);
code_t spi_master_get_slave(spi_master_t *self, inst_num_t slave_inst, spi_slave_t **slave);
// makes target the device the master talks to and configures the bus for it.
// does not assert the target's CS: a transfer or spi_slave_select does that.
code_t spi_master_set_target(spi_master_t *self, spi_slave_t *target, bool force);
code_t spi_master_clear_target(spi_master_t *self);

/********* SPI_SLAVE *********/
// chip select (CS) rules, see src/os/io/README.md:
//  - a single read or write asserts CS before it starts and releases it when it ends.
//  - to keep CS asserted over several of them, call spi_slave_select(slave, true, ...)
//    first and spi_slave_select(slave, false, ...) afterwards.
spi_slave_t *spi_slave_create(spi_bus_t *bus, spi_device_t *device, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, char *name, serial_config_t *config);
// initializes a new spi_slave device instance to be communicated with by the provided spi bus
code_t spi_slave_init(spi_slave_t *self, spi_bus_t *spi, spi_device_t *device, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, char *name, serial_config_t *config);
int spi_slave_write(spi_slave_t *self, void *buf, len_t len);
int spi_slave_read_write(spi_slave_t *self, void *read_buf, void *write_buf, len_t len);
// asserts or releases the slave's CS. selecting also makes it the master's target.
code_t spi_slave_select(spi_slave_t *self, bool selected, bool force);
bool spi_slave_is_selected(spi_slave_t *self);
// the pair every transfer runs between: takes the bus and asserts CS if it isn't
// already, then releases CS only if begin asserted it. used by spi_slave_write,
// spi_slave_read_write and the bus stream. a port's own transfer code should use it too.
code_t spi_slave_begin_transfer(spi_slave_t *self, bool *release_cs);
code_t spi_slave_end_transfer(spi_slave_t *self, bool release_cs);
void spi_slave_dispose(spi_slave_t *self);

/********* SPI_SERIAL_INTERFACE *********/
serial_interface_t *spi_master_serial_interface_create(spi_master_t *master, bool can_read, bool can_write);
code_t spi_master_serial_interface_init(spi_serial_interface_t *self, spi_master_t *master, bool can_read, bool can_write);
serial_interface_t *spi_slave_serial_interface_create(spi_slave_t *slave, bool can_read, bool can_write);
code_t spi_slave_serial_interface_init(spi_serial_interface_t *self, spi_slave_t *slave, bool can_read, bool can_write);

#endif