
#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/serial.h"
#include "t3/core/stream.h"
#include "t3/hal/irq.h"
#include "t3/containers/arraylist.h"


#if HAL_CAPS(SPI)

#define SPI_DEF_BAUDRATE 115200
#define SPI_MIN_BAUDRATE 3000


typedef struct __spi_bus spi_bus_t;
typedef struct __spi_device spi_device_t;
typedef struct __spi_master spi_master_t;
typedef struct __spi_slave spi_slave_t;


typedef enum {
    SPI_MODE_UNKNOWN,
    SPI_MODE_MASTER,
    SPI_MODE_SLAVE,
} spi_mode_t;

// represents a single spi device on a bus, which may be a master or slave
// how the device communicates with the bus is determined by the mode
typedef struct __spi_device {
    debug_name_ref()
    spi_mode_t mode;
    union {
        spi_master_t *master;
        spi_slave_t *slave;
    };
} spi_device_t;

typedef struct __spi_master {
    debug_name()
    spi_bus_t *bus;
    spi_device_t *device;
} spi_master_t;

typedef struct {
    inst_num_t bus_inst_num;
    inst_num_t slave_inst_num;
} spi_slave_inst_num_t;

// represents a single device on an spi bus, which may have it's own chip select pin and other configuration
typedef struct __spi_slave {
    debug_name()
    serial_config_t config;
    spi_bus_t *bus;
    io_pin_t *cs;
    spi_device_t *device;
    spi_slave_inst_num_t inst_num;
} spi_slave_t; // spi_slave_t?

typedef struct __spi_bus {
    debug_name()
    // serial_config_t config;
    spi_device_t local_device;
    inst_num_t inst_num;
    struct __board *board;
    spi_master_t master;
    arraylist_t slaves;
    spi_device_t *target;
    io_pin_t *sck;
    io_pin_t *mosi;
    io_pin_t *miso;
    // io_pin_t *cs;
    stream_t stream;
    baudrate_t actual_baudrate;
    void *impl;
#if HAL_CAPS(IRQ)
    irq_t *irq;
#endif
} spi_bus_t; // TODO: rename to spi_bus_t? or spi_inst_t? spi_master_t?




// configures the provided serial_config_t with default values for the hardware platform
extern void hal_spi_default_config(serial_config_t *config);
// initializes the spi hardware instance and any used streams and other resources needed making it ready for use
// based on the provided config, but does not yet activate or claim any pins
extern code_t hal_spi_init(spi_bus_t *self);
// will assign the default pins to the instance based on it's inst_num, if they are not already set.
// if they are set, it will attempt to claim them.
extern code_t hal_spi_default_pins(spi_bus_t *self);
// will activate the spi hardware instance, claiming all used pins if they are not already claimed
// and locking the instance from being activated again until it has been deactivated
extern code_t hal_spi_activate(spi_bus_t *self);
extern code_t hal_spi_bus_add_slave(spi_bus_t *self, spi_slave_t *slave);
// TODO: update these (and UART/I2C/etc) to use byte_t instead of buf/len, or eliminate and only use stream? maybe move these to non-hal io layer?
extern int hal_spi_read_write(spi_bus_t *self, byte_t *read_buf, byte_t *write_buf, size_t len);
extern int hal_spi_write(spi_bus_t *self, byte_t *buf, size_t len);
// will configure, or reconfigure, they spi hardware instance with the current config if it has changed
extern code_t hal_spi_configure(spi_bus_t *self, serial_config_t *config); // necessary?
// determines whether the spi instance is reserved by the hardware for other purposes. 
// returns true if the instance is reserved and should not be used by the application
// returns false if the instance is available for use by software
extern bool hal_spi_is_reserved(inst_num_t inst_num);
extern bool hal_spi_can_read(spi_bus_t *self);
extern bool hal_spi_can_write(spi_bus_t *self);
extern code_t hal_spi_deinit(spi_bus_t *self);

#endif