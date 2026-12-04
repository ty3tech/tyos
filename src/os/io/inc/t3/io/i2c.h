#pragma once


#include "t3/core.h"
#include "t3/hal/i2c.h"
#include "t3/io/serial.h"
#include "t3/io/pins.h"


#if OS_CAPS(IO_I2C)

// The I2C layer is built like the SPI layer (t3/io/spi.h): a bus, a master or slave
// device on it, and one stream per bus. The workflow is the same:
//
//     i2c_bus_t *bus = board_get_i2c(board, 0);
//     i2c_bus_activate_master(bus, &master, scl, sda, I2C_MASTER_FLAG_AUTO_SET_TARGET);
//     i2c_slave_init(&slave, bus, NULL, 0x3c, I2C_SLAVE_FLAG_NONE, "oled", NULL);
//     i2c_master_add_slave(&master, &slave);
//     i2c_slave_write(&slave, buf, len);
//
// Where the two differ, and why, is in src/os/io/README.md.


//**** I2C_CONFIG ****//
void i2c_default_config(serial_config_t *config);
void i2c_validate_config(serial_config_t *config);
// true for an address a device can have (I2C_ADDR_MIN to I2C_ADDR_MAX)
bool i2c_addr_is_valid(i2c_addr_t addr);


//**** I2C_DEVICE ****//
i2c_device_t *i2c_device_create(i2c_bus_t *bus);
code_t i2c_device_init(i2c_device_t *device, i2c_bus_t *bus);
code_t i2c_device_master_init(i2c_device_t *device, i2c_bus_t *bus, i2c_master_t *master);
code_t i2c_device_slave_init(i2c_device_t *device, i2c_bus_t *bus, i2c_slave_t *slave);


//**** I2C_BUS ****//
// initializes the i2c_bus without activating it for use
code_t i2c_bus_init(i2c_bus_t *self, inst_num_t inst_num);
bool i2c_bus_is_master(i2c_bus_t *self);
bool i2c_bus_is_slave(i2c_bus_t *self);
// true once the bus has been activated as a master or a slave
bool i2c_bus_is_active(i2c_bus_t *self);
// activate the i2c instance using the system default pins if they are not already set
code_t i2c_bus_activate_default(i2c_bus_t *self);
code_t i2c_bus_get_default_pins(i2c_bus_t *self, io_pin_t **scl, io_pin_t **sda);
// activates the bus with the local instance as its master. scl and sda may be NULL to
// use the pins the bus already has, or the port's default pins for the instance.
// calling it again for a bus that this master already runs is not an error: it returns
// CODE_NO_CHANGE. that is how several drivers share one bus.
code_t i2c_bus_activate_master(i2c_bus_t *self, i2c_master_t *master, io_pin_t *scl,
    io_pin_t *sda, i2c_master_flag_t flags);
// activates the bus with the local instance as a slave that answers to addr.
// NOT IMPLEMENTED on rp2 yet (TODO.md): the port returns CODE_UNIMPLEMENTED.
code_t i2c_bus_activate_slave(i2c_bus_t *self, i2c_slave_t *slave, io_pin_t *scl, io_pin_t *sda,
    i2c_addr_t addr, i2c_slave_flag_t flags, serial_config_t *config);

// The calls below move data to or from the device the bus talks to: the master's
// current target. Each one is a complete I2C transaction, from START to STOP. They
// return the number of bytes moved, or a negative error code:
//  - CODE_NACK: no device acknowledged the target's address.
//  - CODE_TIMEOUT: the transaction did not finish in time (see below).
// A count below what was asked for means the device stopped acknowledging part way.
//
// A master owns the clock, so the stream's read_behavior and write_behavior don't
// change what these do. Only the timeout matters, because a device may stretch the
// clock and a line may be stuck low:
//     bus->stream.cfg.timeout   (ticks). the default is I2C_DEF_TIMEOUT_MS.
// With STREAM_BEHAVIOR_BLOCK_WAIT a transfer waits for ever instead (the write
// behaviour decides for i2c_bus_write, the read behaviour for the two that read).
//
// One call is one transaction, however long the buffer is. It is never split, because
// a device may give the first byte after its address a meaning of its own (a register
// number, or the SSD1306's control byte).

// writes len bytes from buf.
int i2c_bus_write(i2c_bus_t *self, void *buf, len_t len);
int i2c_bus_write_byte(i2c_bus_t *self, uint8_t byte);
// reads len bytes into buf.
int i2c_bus_read(i2c_bus_t *self, void *buf, len_t len);
// writes write_len bytes, then reads read_len bytes, without releasing the bus in
// between (a repeated START). this is how a register is read from most devices.
// returns the number of bytes read.
int i2c_bus_write_read(i2c_bus_t *self, void *write_buf, len_t write_len, void *read_buf, len_t read_len);
// checks whether a device answers at addr, by reading one byte from it.
// returns CODE_SUCCESS if one does, CODE_NACK if none does, or another negative code.
// the bus has to be an active master. the master's target is not involved.
code_t i2c_bus_probe(i2c_bus_t *self, i2c_addr_t addr);
// probes every valid address and stores the ones that answer in found (up to max of
// them). found may be NULL to only count. returns the number of devices that
// answered, or a negative code.
int i2c_bus_scan(i2c_bus_t *self, i2c_addr_t *found, len_t max);
// reconfigures the bus. this happens automatically when the master's list of slaves
// changes (see i2c_master_add_slave), and normally does not need to be called directly.
code_t i2c_bus_configure(i2c_bus_t *self, serial_config_t *config);
// DMA transfers to a device on this bus (a DMA channel with a DMA_PERIPH_I2C
// destination) may need working memory, depending on the port: i2c_bus_dma_buf_size
// returns how many bytes it takes to send len bytes, or 0 if the port needs none.
//
// By default the port allocates that memory the first time it is needed, keeps it, and
// frees it when the bus is disposed. To decide where it comes from (a static array,
// say), hand it over here before the first transfer. buf has to be aligned for 32-bit
// access and stay valid for as long as the bus is used. a transfer that needs more than
// size bytes fails: it is not replaced by an allocation behind your back.
// passing NULL goes back to the default. not while a DMA transfer is running.
len_t i2c_bus_dma_buf_size(i2c_bus_t *self, len_t len);
code_t i2c_bus_set_dma_buf(i2c_bus_t *self, void *buf, len_t size);
void i2c_bus_dispose(i2c_bus_t *self);


/********* I2C_MASTER *********/
code_t i2c_master_init(i2c_master_t *self, i2c_bus_t *bus, i2c_master_flag_t flags, char *name);
// adds a slave to the master, and slows the bus down if this slave needs that: the
// bus always runs at the lowest config.baudrate among the master's slaves.
code_t i2c_master_add_slave(i2c_master_t *self, i2c_slave_t *slave);
code_t i2c_master_remove_slave(i2c_master_t *self, i2c_slave_t *slave);
code_t i2c_master_get_slave(i2c_master_t *self, inst_num_t slave_inst, i2c_slave_t **slave);
// makes target the device the master talks to: bus-level transfers and the bus stream
// go to its address from now on. the bus is not reconfigured, and nothing is sent.
code_t i2c_master_set_target(i2c_master_t *self, i2c_slave_t *target);
code_t i2c_master_clear_target(i2c_master_t *self);
// sets the bus to the lowest config.baudrate among the master's slaves. call it after
// changing a slave's config by hand (i2c_slave_configure does it for you).
code_t i2c_master_update_config(i2c_master_t *self);


/********* I2C_SLAVE *********/
i2c_slave_t *i2c_slave_create(i2c_bus_t *bus, i2c_device_t *device, i2c_addr_t addr,
    i2c_slave_flag_t flags, char *name, serial_config_t *config);
// initializes a new i2c_slave device instance to be communicated with by the provided
// i2c bus. device may be NULL, in which case one is created for it. config may be NULL
// for the default (standard mode, 100 kHz): set config->baudrate to the fastest clock
// the device supports to let the bus run faster.
// add it to the bus's master with i2c_master_add_slave afterwards.
code_t i2c_slave_init(i2c_slave_t *self, i2c_bus_t *bus, i2c_device_t *device, i2c_addr_t addr,
    i2c_slave_flag_t flags, char *name, serial_config_t *config);
// changes the address the slave is reached at
code_t i2c_slave_set_addr(i2c_slave_t *self, i2c_addr_t addr);
// changes the slave's config (its maximum clock speed) and updates the bus to match
code_t i2c_slave_configure(i2c_slave_t *self, serial_config_t *config);
// like the i2c_bus_ calls of the same name, but to this slave and not to whatever the
// master's current target is. if the slave isn't the target, it is made the target
// first when the master has I2C_MASTER_FLAG_AUTO_SET_TARGET, and the call fails otherwise.
int i2c_slave_write(i2c_slave_t *self, void *buf, len_t len);
int i2c_slave_read(i2c_slave_t *self, void *buf, len_t len);
int i2c_slave_write_read(i2c_slave_t *self, void *write_buf, len_t write_len, void *read_buf, len_t read_len);
// checks whether the slave answers at its address. see i2c_bus_probe.
code_t i2c_slave_probe(i2c_slave_t *self);
void i2c_slave_dispose(i2c_slave_t *self);

#endif
