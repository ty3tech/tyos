# rp2 port (RP2040, RP2350)

Port-specific notes for the Raspberry Pi RP2 family. This is a stub: only the sections
below exist so far. For the build, see [docs/build-system.md](../../../docs/build-system.md).

## SPI

Source: [src/spi.c](src/spi.c). The chip has two identical SPI blocks (ARM PL022), SPI0
and SPI1.

> Written 2026-11-18 from reading the code and the pico-sdk. The slave mode and receive
> path below were confirmed on a Pico 2 the same day by the
> [`spi_loopback`](../../modules/tests/spi_loopback/README.md) test (SPI mode 3).

### Pins

| | SCK | TX | RX | CSn |
| --- | --- | --- | --- | --- |
| SPI0 default | pico-sdk board default (GPIO18 on Pico and Pico 2) | board default (GPIO19) | board default (GPIO16) | board default (GPIO17) |
| SPI1 default | GPIO10 | GPIO11 | GPIO8 | GPIO9 |

- **A pin's direction never changes.** TX is always an output and RX is always an input,
  in master and in slave mode. Only SCK and CSn change direction (outputs on a master,
  inputs on a slave).
- **MOSI and MISO name signals, not pins.** `hal_spi_bus_get_default_pins` returns TX as
  MOSI for a master, and RX as MOSI for a slave. MISO is the other one.
- When wiring two devices together, TX goes to RX.
- The pins are claimed and set to the SPI function by `__spi_bus_activate` in
  `src/os/io/spi.c`, before it calls `hal_spi_activate` here.

### Chip select on a master

**Use a plain GPIO.** tyos selects a target by writing its CS pin. A pad has one function
at a time, so once a pin is on the SPI function the SPI block drives it and GPIO writes
no longer reach it. The block then follows its own rules:

- In modes 1 and 3, CS goes low at the first byte and rises when the transmit FIFO runs
  empty.
- In modes 0 and 2, CS pulses high between every byte.
- CS can't stay low across two calls (write a command, then read the reply).
- There is one CS signal per block, so one device per bus. It only comes out on that
  block's CSn pins: GPIO 1, 5, 17, 21 for SPI0 and GPIO 9, 13 for SPI1 on a Pico.

With a GPIO, any pin works, any number of devices can share the bus, and the code decides
when a transaction starts and ends. Hardware CS is only required on the slave side
(below).

The generic SPI layer sets a target's CS up as a GPIO and owns it. The rules for when it
is asserted are in [src/os/io/README.md](../../os/io/README.md#chip-select-and-transfers).
The stream functions in [src/spi.c](src/spi.c) follow them by running between
`spi_slave_begin_transfer` and `spi_slave_end_transfer`.

### Slave mode

- **Set slave mode after `spi_init`, never before.** The pico-sdk's `spi_init` resets the
  whole SPI block, and a reset block is a master. `hal_spi_activate` calls
  `spi_set_slave` straight after `spi_init`. With the order reversed the "slave" is a
  second master: it receives nothing, and it drives SCK and CS against the real master.
  (This was the bug behind "the slave never receives" on 2026-11-18.)
- **The chip-select input must be routed to the SPI block.** A slave only listens while
  its CSn input is asserted. `__spi_bus_activate` sets the local slave's CS pin to the SPI
  function. It must be one of that block's CSn pins. A plain GPIO input is not enough.
- **Use SPI mode 1 or 3 (CPHA = 1) for multi-byte messages.** With CPHA = 0 the PL022
  needs CS raised between every byte. If the master holds CS low for a whole message,
  the reported symptom is that only the first byte arrives. This is a hardware property
  (ARM PL022 TRM, "Motorola SPI frame format"; also
  [pico-examples issue 115](https://github.com/raspberrypi/pico-examples/issues/115)).
- **A slave applies its own config.** On activation a slave bus is configured from its
  `spi_slave_t.config`. A master starts on the port default and is reconfigured for each
  target in `spi_master_set_target`.

### Receive path (slave)

1. `rp2_spi_irq_enable` turns on three interrupt sources: receive FIFO half full,
   receive timeout (data waiting and the line idle for 32 bit periods), and overrun.
2. `__spi_irq_rx_handler` empties the 8-entry hardware FIFO into a 128-byte buffer per
   instance, then raises `IRQ_EVENT_RX` on the bus's `irq_t`. A long message raises the
   event several times.
3. Subscribers run **in interrupt context**. They can collect the data there with
   `stream.read_to_end`, or just note the event and let the main loop collect it. Data
   nobody reads stays in the buffer until it fills; after that new bytes are dropped and
   counted.
4. Every read on a slave bus (`stream.read_to_end`, `stream_read`, `spi_bus_read`) ends
   up in `hal_spi_slave_take_rx`. It masks interrupts, empties the hardware FIFO into the
   same buffer, and copies out what is there. So a read can be polled from the main loop
   without subscribing, and it also returns the last few bytes of a message before their
   timeout interrupt has fired.

**One core is enough.** The SPI blocks shift bits in hardware. While the master's blocking
write runs on a core, the slave's interrupt preempts it on the same core and empties the
FIFO. The limit is time: the FIFO holds 8 bytes and the interrupt fires at 4, so the
handler has 4 byte-times to run (about 280 µs at the default 115200 baud).

The handler reads the data register directly. The pico-sdk's `spi_read_blocking` also
queues a transmit byte for every byte it reads and waits for room to do so, which can
hang a slave.

### What this port provides for moving data

Since 2026-11-20 the port only makes the hardware calls. The bus lock, chip select, the
stream functions and any waiting are in the generic layer
([src/os/io/README.md](../../os/io/README.md#moving-data-one-path-and-whether-a-call-waits)).
None of these waits for the device at the other end:

| Call | Mode | On rp2 |
| --- | --- | --- |
| `hal_spi_transfer` | master | `spi_write_blocking`, `spi_read_blocking` or `spi_write_read_blocking`. They return once the last bit is out, so CS can be released straight after |
| `hal_spi_slave_rx_count` | slave | Bytes waiting in the rx buffer and the hardware FIFO |
| `hal_spi_slave_take_rx` | slave | Step 4 of the receive path above |
| `hal_spi_slave_load_tx` | slave | Writes to the 8-entry TX FIFO while it has room. **Not run on hardware yet** |

### Known gaps

Tracked in [TODO.md](../../../TODO.md) §9: the slave to master direction is untested, a
slave can only queue 8 bytes for sending at a time, and the receive buffer is still a
flat array in this port.

## I2C

Source: [src/i2c.c](src/i2c.c). The chip has two identical I2C blocks (Synopsys
DW_apb_i2c), I2C0 and I2C1. The generic layer is described in
[src/os/io/README.md](../../os/io/README.md#i2c).

> Written 2026-12-03. Master mode was checked on a Pico 2 the same day: an SSD1306
> display on I2C0 (SCL GPIO21, SDA GPIO20) at 400 kHz, writes of up to 1025 bytes and a
> one-byte read.

### Pins

Every GPIO can reach exactly one I2C signal, in a pattern that repeats every 4 pins:

| GPIO % 4 | Signal |
| --- | --- |
| 0 | I2C0 SDA |
| 1 | I2C0 SCL |
| 2 | I2C1 SDA |
| 3 | I2C1 SCL |

`hal_i2c_activate` refuses pins that can't reach the instance. The default pins are
the SDK's (`PICO_DEFAULT_I2C_SCL_PIN` and `_SDA_PIN`, GPIO5 and GPIO4 on a Pico) for the
instance the board file names, and the lowest pair that fits for the other one.

### What this port provides

| Function | Notes |
| --- | --- |
| `hal_i2c_activate` | `i2c_init`: resets the block and leaves it an enabled master at `bus->config.baudrate`. The generic layer routes the pins afterwards. |
| `hal_i2c_configure` | `i2c_set_baudrate`. Speeds above 1 MHz are clamped: the SDK always uses the block's "fast" speed setting. |
| `hal_i2c_transfer` | One transaction with the SDK's blocking calls: a write (without a STOP if a read follows), then a read. |

`hal_i2c_transfer` maps the SDK's results: `PICO_ERROR_GENERIC` becomes `CODE_NACK`, and
`PICO_ERROR_TIMEOUT` becomes `CODE_TIMEOUT`. The SDK gives up on a timeout in the middle
of the transaction and leaves the block as it was, so the port runs `i2c_init` again
before it returns. That recovery has not been exercised on hardware.

The SDK's write waits for each byte to leave the shift register before it queues the
next, so a transfer blocks for its whole length: about 23 ms for a 1025-byte SSD1306
frame at 400 kHz.

### Known gaps

Tracked in [TODO.md](../../../TODO.md) §9d: slave mode, DMA, and transfers that don't
block. Do not link the SDK's `pico_i2c_slave` library to get slave mode: it exports
`i2c_slave_init`, which is also the name of the generic layer's function.
