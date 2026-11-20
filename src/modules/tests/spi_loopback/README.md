# SPI loopback test

Checks SPI end to end on one board. SPI0 runs as a master and SPI1 runs as a slave, joined
by four jumper wires. Twice a second the master sends a random message of 4 to 32 bytes.
The slave receives it through its interrupt, and the module compares what arrived with
what was sent.

> **Status (2026-11-20):** passes on a Pico 2 with the wiring below. This is the version
> that alternates between the stream and the direct calls, running on the generic SPI
> data path. Only the master-to-slave direction is tested.

## Wiring (rp2: Pico, Pico 2)

| Signal | Master (SPI0) | Slave (SPI1) |
| --- | --- | --- |
| SCK | GPIO18 | GPIO10 |
| MOSI (master out, slave in) | GPIO19 (SPI0 TX) | GPIO8 (SPI1 RX) |
| MISO (master in, slave out) | GPIO16 (SPI0 RX) | GPIO11 (SPI1 TX) |
| CS | GPIO17 (output) | GPIO9 (SPI1 CSn, input) |

Things that are easy to get wrong:

- **TX always connects to RX.** On the rp2 a TX pin is always an output and an RX pin is
  always an input, in master and in slave mode. MOSI is the master's TX pin and the
  slave's RX pin. Joining TX to TX puts two outputs against each other.
- **CS needs a pin at each end.** The master drives its CS pin as an output. The slave
  reads its own CS pin as an input, and that pin must be one of the SPI block's CSn pins,
  set to the SPI function. The two CS pins are set in `src/inc/t3/modules/spi_loopback/module.h`.
- The SPI0 pins are the pico-sdk board defaults. The SPI1 pins are the defaults in
  `src/ports/rp2/src/spi.c`.

## What you should see

```text
spi_loopback: starting. SPI0 (master) sends a random message to SPI1 (slave) twice a second
spi_loopback: PASS, 17 bytes (1 passed, 0 failed)
spi_loopback: PASS, 9 bytes (2 passed, 0 failed)
```

A failure is logged as an error and the test carries on with the next message:

- `FAIL, received N of M bytes before the timeout`: the slave got nothing, or only part of
  the message. `0 of M` usually means wiring or chip select.
- `FAIL, data mismatch`: the right number of bytes arrived but they differ. Check that
  both ends use the same SPI mode.
- `received N bytes by polling, but SPI1 raised no IRQ_EVENT_RX` (a warning): the bytes
  reached SPI1, but its interrupt never fired or the event never reached the module.

## How it works

- The link has two ends, so the module uses two `spi_slave_t` objects. `__target` is the
  master's view of the peripheral and owns the CS output. `__slave` is SPI1 itself in
  slave mode and owns the CS input.
- Both ends use **SPI mode 3**. The master holds CS low for a whole message, and an rp2
  slave can only receive a multi-byte message that way when CPHA is 1 (mode 1 or 3). See
  [the rp2 port notes](../../../ports/rp2/README.md#spi).
- The master's CS is a plain GPIO. `spi_master_set_target` only configures the bus for
  the target. The target has `SPI_SLAVE_FLAG_AUTO_SELECT` and
  `SPI_SLAVE_FLAG_AUTO_DESELECT`, so each write asserts CS, sends one message, and
  releases CS. See
  [chip select and transfers](../../../os/io/README.md#chip-select-and-transfers).
- **Each message uses a different pair of calls**, to cover both ways in:
  sending alternates between `stream_write` and `spi_bus_write`, and receiving
  alternates between `stream_read` and `spi_bus_read`. The PASS and FAIL lines say
  which receive call was used. (`stream.read_to_end` is still used to throw away
  anything left over before each message.)
- The update loop doesn't know how much of a message has arrived, so SPI1's
  `read_behavior` is set to `STREAM_BEHAVIOR_AVAILABLE`: a read returns what is there
  and never waits. That one setting covers `spi_bus_read` and the stream. See
  [whether a call waits](../../../os/io/README.md#moving-data-one-path-and-whether-a-call-waits).
- Only `spi_loopback_update` touches the received data. On each pass it appends whatever
  SPI1 has received (`__collect_rx`), then compares and logs once the message is
  complete or has timed out.
- The slave's event handler (`__on_spi1_rx`) runs in interrupt context and only counts
  events. A message is at least 4 bytes, which is enough to raise the receive interrupt,
  so a message that arrives with a count of zero means the interrupt path is broken.
- `spi_loopback_init` brings the two ends up in an order that keeps the shared lines
  quiet: slave CS pin to input, then the master, then the slave bus, then the master
  switches to the target's SPI mode with CS still inactive.

## Not covered yet

- Slave to master. The slave never loads its transmit FIFO, so the master reads zeros.
  The call to do it exists now (a write on the slave bus) but has never run.
- A master read, the stream's byte functions, and the waiting behaviours (the slave only
  reads with `STREAM_BEHAVIOR_AVAILABLE`).
- Other ports. The pin numbers above are for rp2.
