# io layer (`src/os/io`)

Generic drivers for on-chip peripherals. They call the port through the `hal_*` functions
declared in `src/os/hal`. This is a stub: only SPI is described so far.

## SPI

Source: [spi.c](spi.c), API in [inc/t3/io/spi.h](inc/t3/io/spi.h). The hardware side is in
the port (`hal_spi_*`). For the rp2 port see
[src/ports/rp2/README.md](../../ports/rp2/README.md#spi). The
[`spi_loopback`](../../modules/tests/spi_loopback/README.md) test module is a small
working example.

### Objects

| Object | What it is |
| --- | --- |
| `spi_bus_t` | One hardware SPI instance. Owns the SCK, MOSI and MISO pins, a stream, and a `local_device`. |
| `spi_device_t` | Says whether a device is a master or a slave, and points to it. |
| `spi_master_t` | The local instance running as a master. Has a list of slaves and one current `target`. |
| `spi_slave_t` | One of two things, see below. |

A `spi_slave_t` is either:

- **A remote peripheral** that the local master talks to (a display, a sensor). It has its
  own `spi_device_t`. Its CS pin is an output that tyos drives.
- **The local instance running as a slave.** Its device is the bus's own `local_device`.
  Its CS pin is an input that the remote master drives.

The code tells them apart by the device pointer (`__spi_slave_is_local`).

### Setting up a master with one peripheral

```c
spi_master_init(&master, bus, &bus->local_device, "my_master");
spi_device_init(&target_device, bus);
spi_slave_init(&target, bus, &target_device, cs_pin, IO_PIN_ACTIVE_LOW, "my_target", &config);
spi_bus_activate_default(bus);
spi_master_add_slave(&master, &target);
spi_master_set_target(&master, &target, false);

stream_write(&bus->stream, data, len);   // asserts CS, sends, releases CS
```

### Chip select and transfers

> Current behaviour, decided and implemented on 2026-11-18, and confirmed on a Pico 2 by
> the `spi_loopback` test (single transfers through the bus stream; the select-first
> form has not been exercised on hardware). Before that, `spi_master_set_target`
> asserted CS and left it asserted.

- **CS is a plain GPIO output that tyos writes.** `spi_slave_init` and
  `spi_master_add_slave` set it up at its inactive level. It is never put on the SPI
  pin function (why: [rp2 notes](../../ports/rp2/README.md#chip-select-on-a-master)).
- **The target is the device the bus is configured for.** `spi_master_set_target` applies
  that device's config (SPI mode, baud rate). It does not assert CS. The bus is only
  reconfigured while CS is inactive, so no device sees the clock line change level.
- **A transfer asserts CS, moves the data, and releases CS.** Every transfer runs between
  `spi_slave_begin_transfer` and `spi_slave_end_transfer`. Begin takes the bus lock (when
  `CFG_IO_SPI_ATOMIC_OPS` is on) and asserts CS. End releases both.
- **To keep CS asserted over several transfers, select first.** A transfer that finds CS
  already asserted leaves it asserted when it ends:

  ```c
  spi_slave_select(&target, true, false);     // sets the target, asserts CS
  stream_write(&bus->stream, cmd, 1);
  stream_write(&bus->stream, args, 4);
  spi_slave_select(&target, false, false);    // releases CS
  ```

- **Changing targets** needs no extra step as long as the current target is not
  selected. If it is, `spi_master_set_target` fails unless `force` is set.
- **The local instance in slave mode** has no CS to drive. Begin and end leave CS alone
  for it.

What handles CS for you, and what does not:

| Call | CS |
| --- | --- |
| `spi_slave_write`, `spi_slave_read_write` | Asserted and released around the call |
| The bus stream: `stream_write`, `stream_read`, and the byte versions | Same, for the master's current target |
| `spi_slave_select` | Asserts or releases, and stays that way |
| `spi_bus_write`, `spi_bus_read`, `spi_bus_read_write` | Not touched. These only move data. |

Open work is in [TODO.md](../../../TODO.md) §9a.
