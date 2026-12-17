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
frame at 400 kHz. DMA (below) takes the same time on the wire but does not hold the CPU.

### DMA to an I2C device

> Written 2026-12-03. Running on a Pico 2 with SSD1306 frames (1025 bytes, I2C0), and
> checked with a logic analyzer on 2026-12-04: one transaction and one STOP per frame,
> every byte acknowledged, no clock stretching, 24.8 ms per frame at 400 kHz. The abort
> and NACK paths have not run. Open items are in [TODO.md](../../../TODO.md) §9d.

A DMA channel with a `DMA_PERIPH_I2C` destination (its id is the `i2c_slave_t`) sends a
buffer of bytes from RAM as one transaction. It can't simply point the channel at the
bytes, because the block has no "send N bytes" setting. Every entry of its transmit
FIFO is a command word, written to the `data_cmd` register:

| Bits | Meaning |
| --- | --- |
| 0-7 | the data byte |
| 8 | 0 = write that byte, 1 = read a byte instead |
| 9 | send a STOP after this byte |
| 10 | send a repeated START before this byte |

START and the address (the `tar` register) go out by themselves with the first word. A
STOP only happens when bit 9 is set on the last word; if the FIFO runs empty without
it the block holds SCL low and waits. And a byte-wide DMA write would not even leave
those bits alone: the chip treats every register write as 32 bits and repeats the byte
in every byte lane, so `0x03` would arrive as `0x0303` ("read, then STOP").

So for each transfer (`hal_dma_ch_start` → `rp2_i2c_dma_begin` in `src/i2c.c`):

1. Wait for the previous transaction on the bus to be over.
2. Expand the bytes into 16-bit words in the bus's working buffer and set the STOP bit
   on the last one. The caller's buffer is not read after this point.
3. Disable the block, write the slave's address to `tar`, enable it.
4. Run the channel with 16-bit transfers from the working buffer to `data_cmd`.

**The working buffer** is 2 bytes per byte sent (`i2c_bus_dma_buf_size`): 2050 bytes for
an SSD1306 frame. By default the port allocates it on the first transfer, keeps it for
the life of the bus (it only grows if a longer transfer comes along) and frees it in
`hal_i2c_deinit`. Nothing is allocated per frame. To supply the memory yourself, call
`i2c_bus_set_dma_buf(bus, buf, size)` before the first transfer; a transfer that needs
more than that then fails instead of allocating.

**The end of a transfer.** The channel is finished when the last word is in the FIFO,
which is up to 16 bytes (0.4 ms at 400 kHz) before the STOP. The completion interrupt
does not wait for that. Instead everything that starts a transaction, blocking or DMA,
first waits for the bus to be idle (`__i2c_wait_idle`). A transfer the device did not
acknowledge is noticed there too and logged; the block has thrown the rest of the
words away by then. An aborted channel (`dma_ch_abort`) uses the block's own abort
request, which sends a STOP.

A blocking transfer that is started while a DMA transfer is running waits for it, up to
its own timeout.

### Known gaps

Tracked in [TODO.md](../../../TODO.md) §9d: slave mode, transfers driven by interrupts,
and what is left of DMA. Do not link the SDK's `pico_i2c_slave` library to get slave mode: it exports
`i2c_slave_init`, which is also the name of the generic layer's function.

## Flash

Source: [src/flash.c](src/flash.c). It is the `storage_interface_t` for the QSPI flash that
the firmware itself runs from. The generic side is described in
[src/os/io/README.md](../../os/io/README.md#storage).

Status (2026-12-17): checked on the Pico 2 with `blktest` in tsh while core 1 was running
its scheduler, so through the lockout path. The path for an idle core 1 was not run.

### Layout

The flash is one storage device named `FLASH` at `XIP_BASE` (0x10000000), size
`BOARD_FLASH_STORAGE_SIZE` (4 MB on the Pico 2). The partitions are macros at the top of
`flash.c`:

| Partition | Size | Permissions | Use |
| --- | --- | --- | --- |
| `ROM` | the rest | read, execute | The firmware image. |
| `STOR` | 1 MB (`FLASH_PERSISTENT_SIZE`) | read, write, erase, sync | Data, littlefs. |
| `FSWAP` | 64 KB (`FLASH_BLOCK_SIZE`) | none | Reserved for a write journal. Unused. |

Units, from the SDK: page 256 bytes (program), sector 4096 bytes (erase), block 65536.

### Rules the driver enforces

- **Program**: offset and length are multiples of 256. **Erase**: multiples of 4096.
  Anything else is refused with `CODE_INVALID_ARGS`. The SDK calls only assert this in
  debug builds.
- **Nothing may touch the firmware image.** A program or erase below
  `__flash_binary_end` is refused with `CODE_ACCESS_DENIED`, whatever the partition table
  says. At init the driver logs an error if the image is larger than `ROM`.
- **Every program and erase is verified** by reading back through XIP. A program that
  does not read back fails with `CODE_IO_ERROR`. The usual cause is that the range was not
  erased.
- **Read** is a memcpy from the XIP address.
- **A source buffer that is itself in flash** (a string literal, a `const` table) is
  copied through a 256-byte buffer on the stack, one page at a time, because flash can't
  be read while it is being programmed.

### Interrupts and the other core

While the SDK's `flash_range_program` or `flash_range_erase` runs, XIP is off: no code
and no data can be read from flash, on either core. Those two functions live in ram.
Everything else, including every interrupt handler, may not run. `__flash_exec` picks one
of three cases:

| Other core | What happens |
| --- | --- |
| Is a lockout victim (`multicore_lockout_victim_init` was called on it) | `flash_safe_execute`: parks the other core in ram and turns interrupts off on this one. |
| Not running | Interrupts off on this core, then the call. |
| Running, not a lockout victim | Refused with `CODE_INVALID_STATE`. |

`flash_safe_execute` on its own returns `PICO_ERROR_NOT_PERMITTED` in the second case,
which is why the driver handles it.

Interrupts stay off for the whole operation: well under a millisecond for a page program,
about 50 ms for a sector erase (the chip's worst case is several hundred).

Each core registers itself as a lockout victim: core 0 in `hal_cpu_core_init`, core 1 at
the start of `__multicore_entry` ([src/cpu.c](src/cpu.c)). `multicore_lockout_victim_init`
registers the core it is called on, so it can't be done for core 1 from core 0. Being a
victim hands the core's SIO fifo interrupt to the SDK's lockout handler, which pops every
word and drops what is not a lockout request.

If the other core has its interrupts off for more than `FLASH_MULTICORE_TIMEOUT_MS`
(100 ms) it can't be parked, and the operation fails with a timeout.

### Known gaps

- A flash operation started on core 1 has not been tried.
- A long erase is not split up, so interrupts are off, and the other core is parked, for
  all of it.
- tyos signals over the inter-core fifo no longer reach a handler (TODO 15a).
