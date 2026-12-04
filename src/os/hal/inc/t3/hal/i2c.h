#pragma once


#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/serial.h"
#include "t3/core/stream.h"
#include "t3/containers/arraylist.h"
#include "t3/core/atomic.h"


// standard mode. every I2C device supports it, so it is the speed of a bus that knows
// nothing else about what is connected to it.
#define I2C_DEF_BAUDRATE 100000
#define I2C_MIN_BAUDRATE 1000
// high-speed mode. anything above this is not I2C.
#define I2C_MAX_BAUDRATE 3400000

// how long one transfer may take before it is given up, unless the bus stream's config
// says otherwise (stream.cfg.timeout). unlike SPI, an I2C master can be held up by the
// other end (clock stretching) or by a line that is stuck low, so it needs a limit too.
#ifndef I2C_DEF_TIMEOUT_MS
#define I2C_DEF_TIMEOUT_MS 1000
#endif


typedef struct __i2c_bus i2c_bus_t;
typedef struct __i2c_device i2c_device_t;
typedef struct __i2c_master i2c_master_t;
typedef struct __i2c_slave i2c_slave_t;


typedef enum {
    I2C_MODE_UNKNOWN,
    I2C_MODE_MASTER,
    I2C_MODE_SLAVE,
} i2c_mode_t;

// a 7-bit address. 10-bit addressing is not supported.
typedef uint8_t i2c_addr_t;

// the first and last address a device can have. 0x00-0x07 and 0x78-0x7f are reserved
// by the I2C specification.
#define I2C_ADDR_MIN 0x08
#define I2C_ADDR_MAX 0x77
#define I2C_ADDR_INVALID 0x7f

// these are bit flags and can be combined with |, so each one needs its own bit
typedef enum {
    I2C_MASTER_FLAG_NONE = 0,
    // a transfer to a slave that is not the master's target makes it the target first.
    // without this flag such a transfer fails, and i2c_master_set_target has to be
    // called first. a bus-level transfer (i2c_bus_write and so on, or the bus stream)
    // with no target set picks the master's slave by itself, but only when the master
    // has exactly one.
    I2C_MASTER_FLAG_AUTO_SET_TARGET = 1 << 0,
} i2c_master_flag_t;

// these are bit flags and can be combined with |, so each one needs its own bit
typedef enum {
    I2C_SLAVE_FLAG_NONE = 0,
} i2c_slave_flag_t;

// represents a single i2c device on a bus, which may be a master or slave.
// how the device communicates with the bus is determined by the mode
typedef struct __i2c_device {
    debug_name_ref()
    i2c_mode_t mode;
    union {
        i2c_master_t *master;
        i2c_slave_t *slave;
    };
} i2c_device_t;

// represents a device in master mode on an I2C bus. it generally is local to the board
// it resides on and may talk to multiple slave devices.
typedef struct __i2c_master {
    debug_name()
    i2c_bus_t *bus;
    i2c_device_t *device;
    arraylist_t slaves;
    i2c_slave_t *target;
    i2c_master_flag_t flags;
#if OS_CAPS(CORE_EVENTS)
    event_t on_target_change;
#endif
} i2c_master_t;

typedef struct {
    inst_num_t bus_inst_num;
    inst_num_t slave_inst_num;
} i2c_slave_inst_num_t;

// represents a device in slave mode on an I2C bus. it could be a remote peripheral
// that the local master talks to, or the local I2C instance in slave mode.
// where an SPI slave has a CS pin, an I2C slave has an address.
typedef struct __i2c_slave {
    debug_name()
    // only the baudrate is used: it is the fastest clock this device can follow.
    // the bus runs at the lowest value among the master's slaves (see i2c_bus_t.config).
    serial_config_t config;
    i2c_bus_t *bus;
    i2c_addr_t addr;
    i2c_device_t *device;
    i2c_slave_inst_num_t inst_num;
    i2c_slave_flag_t flags;
} i2c_slave_t;

// represents an I2C bus instance, which may have a local master device and multiple
// connected slave devices, or be configured as a slave device and act as a peripheral
// to a remote I2C master.
typedef struct __i2c_bus {
    debug_name()
    i2c_device_t local_device;
    inst_num_t inst_num;
    struct __board *board;
    io_pin_t *scl;
    io_pin_t *sda;
    // moves data to and from the device the bus talks to: the master's current target,
    // or the remote master when the bus is a slave. see t3/io/i2c.h.
    stream_t stream;
    // what the bus is configured with. on SPI every target brings its own config, but
    // an I2C bus has one clock speed that all of its devices have to cope with, because
    // they all listen to every transfer.
    serial_config_t config;
    baudrate_t actual_baudrate;
    bool is_active;
    // working memory for DMA transfers to a device on this bus, on ports that need any
    // (see hal_i2c_dma_buf_size). set with i2c_bus_set_dma_buf, or left NULL for the
    // port to allocate on the first transfer. dma_buf_owned: the port allocated it and
    // frees it in hal_i2c_deinit.
    void *dma_buf;
    len_t dma_buf_size;
    bool dma_buf_owned;
    void *impl;
} i2c_bus_t;



// configures the provided serial_config_t with default values for the hardware platform
extern void hal_i2c_default_config(serial_config_t *config);
// initializes the i2c hardware instance and any resources it needs, but does not yet
// activate it or claim any pins
extern code_t hal_i2c_init(i2c_bus_t *self);
// will retrieve the default pins of the instance based on it's inst_num.
// either pointer may be NULL when that pin is not wanted.
extern code_t hal_i2c_bus_get_default_pins(i2c_bus_t *self, io_pin_t **scl, io_pin_t **sda);
// will assign the default pins to the instance based on it's inst_num, for any pin
// that is not already set.
extern code_t hal_i2c_default_pins(i2c_bus_t *self);
// will activate the i2c hardware instance as a master or a slave, as self->local_device
// says, and configure it with self->config. the generic layer has already claimed the
// pins and set their function.
extern code_t hal_i2c_activate(i2c_bus_t *self);
// will configure, or reconfigure, the i2c hardware instance with the given config and
// store the clock speed it ended up with in self->actual_baudrate.
// should be safe to call multiple times
extern code_t hal_i2c_configure(i2c_bus_t *self, serial_config_t *config);

// ---- moving data ----
//
// This one call is all a port has to provide to move data as a master. It only touches
// the hardware. The generic layer (src/os/io/i2c.c) does everything around it: it picks
// the device, serves the bus stream, and decides on the timeout.

// master only. one I2C transaction with the device at addr:
//     START, addr+W, tx_len bytes from tx, [repeated START, addr+R, rx_len bytes into rx], STOP
// the write part is skipped when tx_len is 0 and the read part when rx_len is 0. one of
// the two has to be there. with both, there is no STOP in between: that is how a
// register is read from most devices (write the register number, then read its value).
//
// timeout is in ticks and covers the whole transaction. 0 means wait for ever.
//
// returns the number of bytes moved (written plus read), or a negative code:
//  - CODE_NACK: nothing acknowledged the address. no such device on the bus.
//  - CODE_TIMEOUT: the transaction did not finish in time. the port has to leave the
//    hardware usable for the next transaction.
// a count below tx_len + rx_len means the device stopped acknowledging data part way.
extern int hal_i2c_transfer(i2c_bus_t *self, i2c_addr_t addr, byte_t *tx, len_t tx_len, byte_t *rx, len_t rx_len, ticks_t timeout);
extern code_t hal_i2c_deinit(i2c_bus_t *self);

// ---- DMA ----
//
// A DMA channel with a DMA_PERIPH_I2C destination sends a buffer to an I2C device as
// one transaction (t3/io/dma.h). Some I2C hardware can't take the caller's bytes as
// they are and needs them converted into a buffer of its own first. On rp2 every byte
// becomes a 16-bit command word.
//
// how many bytes of working memory the port needs to send len bytes by DMA. 0 when it
// needs none. optional: the default returns 0.
extern len_t hal_i2c_dma_buf_size(i2c_bus_t *self, len_t len);
