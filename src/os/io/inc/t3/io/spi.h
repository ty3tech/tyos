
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
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num_t);
// activate the spi instance using the system default pins if they are not already set
code_t spi_bus_activate_default(spi_bus_t *self);
// activate the spi instance using the provided pins
// code_t spi_bus_activate(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso);
int spi_bus_read_write(spi_bus_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len);
int spi_bus_write(spi_bus_t *self, uint8_t *buf, size_t len);
code_t spi_bus_configure(spi_bus_t *self, serial_config_t *config);
void spi_bus_dispose(spi_bus_t *self);
code_t spi_bus_set_target(spi_bus_t *self, spi_device_t *target);
code_t spi_bus_clear_target(spi_bus_t *self);


/********* SPI_MASTER *********/
code_t spi_bus_set_master(spi_bus_t *self, spi_device_t *master_device, char *name);
code_t spi_bus_remove_master(spi_bus_t *self);
// activates the SPI bus in master mode
code_t spi_bus_activate_master_mode(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso);

/********* SPI_SLAVE *********/
spi_slave_t *spi_slave_create(spi_bus_t *bus, io_pin_t *cs, spi_device_t *device, 
    char *name, serial_config_t *config);
// initializes a new spi_slave device instance to be communicated with by the provided spi bus
code_t spi_slave_init(spi_slave_t *self, spi_bus_t *spi, io_pin_t *cs, spi_device_t *device, 
    char *name, serial_config_t *config);
// activates the SPI bus in slave mode
code_t spi_bus_activate_slave_mode(spi_bus_t *self, io_pin_t *sck, io_pin_t *mosi, io_pin_t *miso, io_pin_t *cs, serial_config_t *slave_config, spi_slave_t *slave, char *name);
code_t spi_bus_add_slave(spi_bus_t *self, spi_slave_t *slave);
code_t spi_bus_get_slave(spi_bus_t *self, inst_num_t slave_inst, spi_slave_t **slave);
code_t spi_bus_remove_slave(spi_bus_t *self, spi_slave_t *slave);
int spi_slave_write(spi_slave_t *self, uint8_t *buf, size_t len);
int spi_slave_read_write(spi_slave_t *self, uint8_t *read_buf, uint8_t *write_buf, size_t len);
code_t spi_slave_select(spi_slave_t *self, bool selected);
bool spi_slave_is_selected(spi_slave_t *self);
void spi_slave_dispose(spi_slave_t *self);

/********* SPI_SERIAL_INTERFACE *********/
serial_interface_t *spi_master_serial_interface_create(spi_master_t *master, bool can_read, bool can_write);
code_t spi_master_serial_interface_init(spi_serial_interface_t *self, spi_master_t *master, bool can_read, bool can_write);
serial_interface_t *spi_slave_serial_interface_create(spi_slave_t *slave, bool can_read, bool can_write);
code_t spi_slave_serial_interface_init(spi_serial_interface_t *self, spi_slave_t *slave, bool can_read, bool can_write);

#endif