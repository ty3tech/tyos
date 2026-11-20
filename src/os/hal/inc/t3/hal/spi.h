
#pragma once

#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/hal/serial.h"
#include "t3/core/stream.h"
#include "t3/hal/irq.h"
#include "t3/containers/arraylist.h"
#include "t3/core/atomic.h"


#if HAL_CAPS(SPI)

#define SPI_DEF_BAUDRATE 115200
#define SPI_MIN_BAUDRATE 3000

// how long a blocking read or write on a bus in slave mode waits for the remote master,
// unless the bus stream's config says otherwise (stream.cfg.timeout)
#ifndef SPI_DEF_TIMEOUT_MS
#define SPI_DEF_TIMEOUT_MS 2000
#endif


typedef struct __spi_bus spi_bus_t;
typedef struct __spi_device spi_device_t;
typedef struct __spi_master spi_master_t;
typedef struct __spi_slave spi_slave_t;


typedef enum {
    SPI_MODE_UNKNOWN,
    SPI_MODE_MASTER,
    SPI_MODE_SLAVE,
} spi_mode_t;

// these are bit flags and can be combined with |, so each one needs its own bit
typedef enum {
    SPI_MASTER_FLAG_NONE = 0,
    // Automatically set the target when selecting a slave's CS pin, or when initiating a transfer
    // only if the master has a single slave device connected. otherwise it must be set manually and
    // an error will be raised if there are multiple slaves and the target is not set manually.
    SPI_MASTER_FLAG_AUTO_SET_TARGET = 1 << 0,
    // Automatically clear the current target when deselecting its CS pin.
    SPI_MASTER_FLAG_AUTO_CLEAR_TARGET = 1 << 1,
} spi_master_flag_t;

// these are bit flags and can be combined with |, so each one needs its own bit
typedef enum {
    SPI_SLAVE_FLAG_NONE = 0,
    // Remote slave only. Automatically select the slave device if its CS pin is not already asserted when a transfer is initiated.
    // If not set, the slave device must be manually selected before initiating a transfer.
    SPI_SLAVE_FLAG_AUTO_SELECT = 1 << 0,
    // Remote slave only. Automatically deselect the slave device after a transfer is completed. If set, this will prevent 
    // multi-transfer transactions from keeping the CS pin asserted, as it will be automatically released after each transfer.
    // Use this flag if you want each transfer to automatically handle CS assertion and deassertion and
    // the slave device does not depend on the CS pin remaining asserted across multiple transfers.
    SPI_SLAVE_FLAG_AUTO_DESELECT = 1 << 1,
} spi_slave_flag_t;

// represents a single spi device on a bus, which may be a master or slave.
// how the device communicates with the bus is determined by the mode
typedef struct __spi_device {
    debug_name_ref()
    spi_mode_t mode;
    union {
        spi_master_t *master;
        spi_slave_t *slave;
    };
} spi_device_t;

// represents an device in  master mode on an SPI bus. it generally is
// local to the board it resides on and may contain multiple slave devices.
typedef struct __spi_master {
    debug_name()
    spi_bus_t *bus;
    spi_device_t *device;
    arraylist_t slaves;
    spi_slave_t *target;
    spi_master_flag_t flags;
#if OS_CAPS(CORE_EVENTS)
    event_t on_target_change;
#endif
} spi_master_t;

typedef struct {
    inst_num_t bus_inst_num;
    inst_num_t slave_inst_num;
} spi_slave_inst_num_t;

// represents an device in slave mode on an SPI bus. it could be a local
// SPI instance in slave mode, or a remote peripheral device connected
// to a master on the SPI bus.
typedef struct __spi_slave {
    debug_name()
    serial_config_t config;
    spi_bus_t *bus;
    io_pin_t *cs;
    spi_device_t *device;
    spi_slave_inst_num_t inst_num;
    spi_slave_flag_t flags;
} spi_slave_t; // spi_slave_t?

// represents an SPI bus instance, which may have a local master device 
// and multiple connected slave devices, or be configured as a slave device
// and act as a peripheral to a remote SPI master.
typedef struct __spi_bus {
    debug_name()
    spi_device_t local_device;
    inst_num_t inst_num;
    struct __board *board;
    io_pin_t *sck;
    io_pin_t *mosi;
    io_pin_t *miso;
    stream_t stream;
    baudrate_t actual_baudrate;
    void *impl;
#if HAL_CAPS(IRQ)
    irq_t *irq;
#endif
#if OS_CAPS(CORE_ATOMIC)
#if CFG_IO_SPI_ATOMIC_OPS
    lock_t lock;
#endif
#endif
} spi_bus_t;




// configures the provided serial_config_t with default values for the hardware platform
extern void hal_spi_default_config(serial_config_t *config);
// initializes the spi hardware instance and any used streams and other resources needed making it ready for use
// based on the provided config, but does not yet activate or claim any pins
extern code_t hal_spi_init(spi_bus_t *self);
// will retrieve the default pins to the instance based on it's inst_num.
extern code_t hal_spi_bus_get_default_pins(spi_bus_t *self, io_pin_t **sck, io_pin_t **mosi, io_pin_t **miso, io_pin_t **cs);
// will assign the default pins to the instance based on it's inst_num.
extern code_t hal_spi_default_pins(spi_bus_t *self);
// will activate the spi hardware instance, claiming all used pins if they are not already claimed
// and locking the instance from being activated again until it has been deactivated
extern code_t hal_spi_activate(spi_bus_t *self);
extern code_t hal_spi_bus_add_slave(spi_bus_t *self, spi_slave_t *slave);

// ---- moving data ----
//
// These four calls are all a port has to provide to move data. They only touch the
// hardware. The generic layer (src/os/io/spi.c) does everything around them: it picks
// the device, takes the bus lock, handles chip select, serves the bus stream, and does
// any waiting.
//
// The one rule: none of them waits for the device at the other end of the wire.
//  - a master owns the clock, so its transfer always finishes, in a known time.
//  - a slave does what is possible right now and says how much that was.
//
// TODO: update these (and UART/I2C/etc) to use byte_t instead of buf/len?

// master only. clocks len bytes: sends tx (zeros when tx is NULL) and stores what comes
// back in rx (discarded when rx is NULL). one of the two may be NULL, not both.
// returns once the last bit has been shifted, so that chip select can be released
// straight afterwards. returns the number of bytes transferred, or a negative code.
extern int hal_spi_transfer(spi_bus_t *self, byte_t *rx, byte_t *tx, len_t len);
// slave only. the number of bytes received from the remote master and not collected yet.
extern len_t hal_spi_slave_rx_count(spi_bus_t *self);
// slave only. copies up to max_len of the bytes received so far into buf and returns
// how many. returns 0 when nothing is waiting. buf may be NULL to discard them.
// must be safe to call from the main loop and from an IRQ_EVENT_RX subscriber.
extern len_t hal_spi_slave_take_rx(spi_bus_t *self, byte_t *buf, len_t max_len);
// slave only. queues up to len bytes for the remote master to clock out, and returns
// how many were accepted. returns 0 when there is no room.
extern len_t hal_spi_slave_load_tx(spi_bus_t *self, byte_t *buf, len_t len);
// will configure, or reconfigure, they spi hardware instance with 
// the current config if it has changed. should be safe to call multiple times
extern code_t hal_spi_configure(spi_bus_t *self, serial_config_t *config); // necessary?
// determines whether the spi instance is reserved by the hardware for other purposes. 
// returns true if the instance is reserved and should not be used by the application
// returns false if the instance is available for use by software
extern bool hal_spi_is_reserved(inst_num_t inst_num);
extern bool hal_spi_can_read(spi_bus_t *self);
extern bool hal_spi_can_write(spi_bus_t *self);
extern code_t hal_spi_deinit(spi_bus_t *self);

#endif