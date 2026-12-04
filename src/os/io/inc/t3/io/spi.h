
#pragma once

#include "t3/core.h"
#include "t3/hal/spi.h"
#include "t3/io/serial.h"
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
code_t spi_device_master_init(spi_device_t *device, spi_bus_t *spi, spi_master_t *master);
code_t spi_device_slave_init(spi_device_t *device, spi_bus_t *spi, spi_slave_t *slave);

//**** SPI_BUS ****//
// initializes the spi_bus without activating it for use
code_t spi_bus_init(spi_bus_t *self, inst_num_t inst_num);
bool spi_bus_is_master(spi_bus_t *self);
bool spi_bus_is_slave(spi_bus_t *self);
// activate the spi instance using the system default pins if they are not already set
code_t spi_bus_activate_default(spi_bus_t *self);
code_t spi_bus_get_default_pins(spi_bus_t *self, io_pin_t **sck, io_pin_t **mosi, 
    io_pin_t **miso, io_pin_t **cs);
code_t spi_bus_activate_master(spi_bus_t *self, spi_master_t *master, io_pin_t *sck, 
    io_pin_t *mosi, io_pin_t *miso, spi_master_flag_t flags);
code_t spi_bus_activate_slave(spi_bus_t *self, spi_slave_t *slave, io_pin_t *sck, io_pin_t *mosi,
    io_pin_t *miso, io_pin_t *cs, io_pin_active_mode_t cs_active_mode, spi_slave_flag_t flags, serial_config_t *config);
// returns true if there is data available to read from the SPI bus, false otherwise.
bool spi_bus_can_read(spi_bus_t *self);
// returns true if the SPI bus is ready to accept data for writing, false otherwise.
bool spi_bus_can_write(spi_bus_t *self);

// The calls below move data to or from the device the bus talks to: the master's
// current target, or the remote master when the bus is a slave. Each one is a complete
// transfer: the bus lock and the target's CS are handled for it (see the SPI_SLAVE
// section). They return the number of bytes moved, or a negative error code.
//
// Whether they wait is set on the bus stream's config, and it applies to these calls
// and to the stream alike:
//     bus->stream.cfg.read_behavior, bus->stream.cfg.write_behavior  (stream_behavior_t)
//     bus->stream.cfg.timeout                                        (ticks)
//  - STREAM_BEHAVIOR_BLOCK_TIMEOUT (the default): wait until len bytes are done or the
//    timeout passes. the default timeout is SPI_DEF_TIMEOUT_MS.
//  - STREAM_BEHAVIOR_BLOCK_WAIT: wait until len bytes are done, however long it takes.
//  - STREAM_BEHAVIOR_AVAILABLE: never wait. read what has arrived, write what fits.
//  - STREAM_BEHAVIOR_ALL_OR_NOTHING: never wait. read len bytes if that many have
//    arrived, otherwise nothing. (not supported for writes.)
// A short count means the wait ended early or there was nothing more to do.
//
// This only matters on a bus in slave mode, where the remote master decides when data
// moves. A master owns the clock: its transfers always complete, and a master read
// always returns exactly len bytes. So a master ignores the behaviour settings.

// writes and reads len bytes at the same time.
// on a slave bus this queues write_buf and then reads, and returns the number read.
int spi_bus_read_write(spi_bus_t *self, void *read_buf, void *write_buf, len_t len);
// writes len bytes from buf.
int spi_bus_write(spi_bus_t *self, void *buf, len_t len);
int spi_bus_write_byte(spi_bus_t *self, uint8_t byte);
// reads len bytes into buf. to read "whatever has arrived" on a slave bus, set
// read_behavior to STREAM_BEHAVIOR_AVAILABLE, or use stream_read_to_end on bus->stream.
int spi_bus_read(spi_bus_t *self, void *buf, len_t len);
// reconfigures the SPI bus with the provided serial configuration. this happens automatically when changing
// the SPI master target, and normally does not need to be called directly.
// returns CODE_SUCCESS on success, or a negative error code if the operation fails.
code_t spi_bus_configure(spi_bus_t *self, serial_config_t *config);
void spi_bus_dispose(spi_bus_t *self);


/********* SPI_MASTER *********/
code_t spi_master_init(spi_master_t *self, spi_bus_t *bus, spi_master_flag_t flags, char *name);
code_t spi_master_add_slave(spi_master_t *self, spi_slave_t *slave);
code_t spi_master_remove_slave(spi_master_t *self, spi_slave_t *slave);
code_t spi_master_get_slave(spi_master_t *self, inst_num_t slave_inst, spi_slave_t **slave);
// makes target the device the master talks to and configures the bus for it.
// does not assert the target's CS: a transfer or spi_slave_select does that.
code_t spi_master_set_target(spi_master_t *self, spi_slave_t *target, bool force);
code_t spi_master_clear_target(spi_master_t *self);

/********* SPI_SLAVE *********/
// chip select (CS) rules, see src/os/io/README.md. what a transfer does with CS is set
// per slave with spi_slave_flag_t:
//  - SPI_SLAVE_FLAG_AUTO_SELECT: a transfer asserts CS if it isn't asserted already.
//    without it the slave has to be selected first, or the transfer fails.
//  - SPI_SLAVE_FLAG_AUTO_DESELECT: every transfer releases CS when it ends.
//  - to keep CS asserted over several transfers, leave AUTO_DESELECT off, and call
//    spi_slave_select(slave, true, ...) first and spi_slave_select(slave, false, ...)
//    afterwards.
spi_slave_t *spi_slave_create(spi_bus_t *bus, spi_device_t *device, io_pin_t *cs, 
    io_pin_active_mode_t cs_active_mode, spi_slave_flag_t flags, char *name, serial_config_t *config);
// initializes a new spi_slave device instance to be communicated with by the provided spi bus
code_t spi_slave_init(spi_slave_t *self, spi_bus_t *spi, spi_device_t *device, io_pin_t *cs, 
    io_pin_active_mode_t cs_active_mode, spi_slave_flag_t flags, char *name, serial_config_t *config);
// like spi_bus_write and spi_bus_read_write, but to this slave and not to whatever the
// master's current target is. if the slave isn't the target, it is made the target
// first when the master has SPI_MASTER_FLAG_AUTO_SET_TARGET, and the call fails otherwise.
int spi_slave_write(spi_slave_t *self, void *buf, len_t len);
int spi_slave_read_write(spi_slave_t *self, void *read_buf, void *write_buf, len_t len);
// asserts or releases the slave's CS. with SPI_MASTER_FLAG_AUTO_SET_TARGET on its
// master, selecting also makes it the master's target.
code_t spi_slave_select(spi_slave_t *self, bool selected, bool force);
bool spi_slave_is_selected(spi_slave_t *self);
// the pair every transfer runs between. begin takes the bus and asserts CS as the
// slave's flags say; end releases CS as the flags say, then releases the bus.
// the generic transfer code in spi.c calls these around the HAL. a port never needs to,
// unless it moves data some other way (DMA for example).
code_t spi_slave_begin_transfer(spi_slave_t *self);
code_t spi_slave_end_transfer(spi_slave_t *self);
void spi_slave_dispose(spi_slave_t *self);

/********* SPI_SERIAL_INTERFACE *********/
// reads and writes follow the bus stream's behaviour settings, like the calls above
serial_interface_t *spi_master_serial_interface_create(spi_master_t *master, bool can_read, bool can_write);
code_t spi_master_serial_interface_init(spi_serial_interface_t *self, spi_master_t *master, bool can_read, bool can_write);
serial_interface_t *spi_slave_serial_interface_create(spi_slave_t *slave, bool can_read, bool can_write);
code_t spi_slave_serial_interface_init(spi_serial_interface_t *self, spi_slave_t *slave, bool can_read, bool can_write);

#endif