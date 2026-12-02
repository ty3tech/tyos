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
spi_master_init(&master, bus, &bus->local_device, SPI_MASTER_FLAG_NONE, "my_master");
spi_device_init(&target_device, bus);
spi_slave_init(&target, bus, &target_device, cs_pin, IO_PIN_ACTIVE_LOW,
    SPI_SLAVE_FLAG_AUTO_SELECT | SPI_SLAVE_FLAG_AUTO_DESELECT, "my_target", &config);
spi_bus_activate_default(bus);
spi_master_add_slave(&master, &target);
spi_master_set_target(&master, &target, false);

stream_write(&bus->stream, data, len);   // asserts CS, sends, releases CS
```

### Chip select and transfers

> Decided and implemented on 2026-11-18, and confirmed on a Pico 2 by the `spi_loopback`
> test. Before that, `spi_master_set_target` asserted CS and left it asserted.
>
> The per-slave and per-master flags below were added on 2026-11-19, and on 2026-11-20
> the transfer handling moved out of the port into this layer (next section). That
> version also passes `spi_loopback` on a Pico 2, with both slave flags set on the
> target. The select-first form has not been exercised on hardware.

What a transfer does with CS is set per slave with `spi_slave_flag_t`
(`src/os/hal/inc/t3/hal/spi.h`):

- `SPI_SLAVE_FLAG_AUTO_SELECT`: a transfer asserts CS if it isn't asserted already.
  Without it, a transfer to a slave that isn't selected fails.
- `SPI_SLAVE_FLAG_AUTO_DESELECT`: every transfer releases CS when it ends, even if the
  caller selected the slave first. Leave it off for a device that needs CS held over
  several transfers.

`spi_master_flag_t` does the same for the target: `SPI_MASTER_FLAG_AUTO_SET_TARGET` and
`SPI_MASTER_FLAG_AUTO_CLEAR_TARGET`.

- **CS is a plain GPIO output that tyos writes.** `spi_slave_init` and
  `spi_master_add_slave` set it up at its inactive level. It is never put on the SPI
  pin function (why: [rp2 notes](../../ports/rp2/README.md#chip-select-on-a-master)).
- **The target is the device the bus is configured for.** `spi_master_set_target` applies
  that device's config (SPI mode, baud rate). It does not assert CS. The bus is only
  reconfigured while CS is inactive, so no device sees the clock line change level.
- **A transfer runs between `spi_slave_begin_transfer` and `spi_slave_end_transfer`.**
  Begin takes the bus lock (when `CFG_IO_SPI_ATOMIC_OPS` is on) and asserts CS as the
  flags above say. End releases CS as the flags say, then the lock. With both flags set,
  a transfer asserts CS, moves the data, and releases CS.
- **To keep CS asserted over several transfers, select first.** A transfer that finds CS
  already asserted leaves it asserted when it ends, as long as the slave does not have
  `SPI_SLAVE_FLAG_AUTO_DESELECT`:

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

Every call that moves data is a transfer, so CS is handled the same way for all of them:

| Call | Who it talks to |
| --- | --- |
| `spi_bus_write`, `spi_bus_read`, `spi_bus_read_write` | The master's current target, or the remote master when the bus is a slave |
| The bus stream: `stream_write`, `stream_read`, and the byte versions | Same |
| `spi_slave_write`, `spi_slave_read_write` | The given slave. It is made the target first if the master has `SPI_MASTER_FLAG_AUTO_SET_TARGET`; otherwise the call fails when it isn't the target |
| `spi_slave_select` | Moves no data. Asserts or releases CS, and it stays that way |

### Moving data: one path, and whether a call waits

> Implemented on 2026-11-20. It replaced a `bool blocking` argument on each call.
> Confirmed on a Pico 2 by `spi_loopback` for: master writes (stream and
> `spi_bus_write`), and slave reads with `STREAM_BEHAVIOR_AVAILABLE` (`stream_read` and
> `spi_bus_read`). Not run on hardware yet: a master read, the byte functions, the
> waiting behaviours, and any write on a slave bus.

Everything in the table above goes through one function, `__spi_transfer` in
[spi.c](spi.c). It finds the device, calls `spi_slave_begin_transfer`, calls the HAL, and
calls `spi_slave_end_transfer`. Nothing else wraps the HAL, and a port never handles the
lock, CS or the stream.

**What a port provides.** Four calls (`src/os/hal/inc/t3/hal/spi.h`), with one rule: none
of them waits for the device at the other end of the wire.

| HAL call | Used by | What it does |
| --- | --- | --- |
| `hal_spi_transfer` | master | Clocks `len` bytes out and/or in. A master owns the clock, so this always finishes |
| `hal_spi_slave_rx_count` | slave | How many received bytes are waiting |
| `hal_spi_slave_take_rx` | slave | Copies out up to `max_len` bytes that have already arrived |
| `hal_spi_slave_load_tx` | slave | Queues up to `len` bytes for the remote master to clock out |

**Whether a call waits** is set on the bus stream's config. It applies to the direct
calls (`spi_bus_read` and so on) as well as to the stream, because both are the same code:

```c
bus->stream.cfg.read_behavior  = STREAM_BEHAVIOR_AVAILABLE;      // never wait for data
bus->stream.cfg.write_behavior = STREAM_BEHAVIOR_BLOCK_TIMEOUT;  // the default
bus->stream.cfg.timeout        = time_convert(500, TIME_PREC_MS, TIME_PREC_TICKS);
```

| Behaviour | Read | Write |
| --- | --- | --- |
| `STREAM_BEHAVIOR_BLOCK_TIMEOUT` (default, 2 s) | Waits for `len` bytes or the timeout | Waits until `len` bytes are queued or the timeout |
| `STREAM_BEHAVIOR_BLOCK_WAIT` | Waits for `len` bytes, however long | Waits until `len` bytes are queued |
| `STREAM_BEHAVIOR_AVAILABLE` | Returns what has arrived | Queues what fits |
| `STREAM_BEHAVIOR_ALL_OR_NOTHING` | `len` bytes if that many have arrived, otherwise none | Not supported (fails) |

- The calls return the number of bytes moved. A short count means the wait ended early
  or there was nothing more to do. `stream_write` returns a code, not a count, so there a
  short write is `CODE_TRUNCATED`.
- **This only matters on a bus in slave mode**, where the remote master decides when
  data moves. A master ignores the settings: its transfers always complete, and a master
  read always returns exactly `len` bytes.
- `stream_read_to_end` returns what has arrived and never waits, whatever
  `read_behavior` says. On a master it returns 0.
- The waits spin. They don't yield to other tasks yet.

**A port can replace a stream function.** `spi_bus_init` assigns the generic ones and then
calls `hal_spi_init`, so anything the port assigns to `bus->stream` there wins.

**Where receive buffering lives.** A slave's received bytes are buffered in the port,
behind `hal_spi_slave_take_rx`. Moving that buffer here is planned, but it needs an
interrupt-safe critical section that generic code can use, and the framework doesn't
have a working one yet (TODO.md §9a and §9b).

Open work is in [TODO.md](../../../TODO.md) §9a.

## DMA channels

Stub: the lifecycle only. The DMA layer is `dma.c`; a port implements the `hal_dma_*`
functions in `t3/hal/dma.h`.

### Lifecycle

Owning a channel and having it set up are separate, and each level has its own pair:

| Level | Enter | Leave |
| --- | --- | --- |
| Owned | `board_claim_available_dma_ch` or `board_claim_dma_ch` | `dma_ch_release` (or `board_release_dma_ch`, which is the same) |
| Set up (source, destination, size) | `dma_ch_change_src` / `dma_ch_change_dst`, then `dma_ch_activate`, or `dma_ch_activate_periphs` | `dma_ch_deactivate` |
| Transferring | `dma_ch_start` | the transfer finishes (`on_finished`), or `dma_ch_abort` |

- **`dma_ch_abort`** stops a transfer. The peripherals are cleaned up exactly as when a
  transfer finishes (an SPI slave's chip select is released once the bytes already handed
  to the SPI have gone out), the channel is idle again and still set up. `on_finished` is
  not emitted.
- **`dma_ch_deactivate`** aborts if needed, turns the channel's interrupt off, and clears
  its peripherals and status, including an error status left by a failed start. The
  channel is still owned and can be set up again.
- **`dma_ch_release`** deactivates if needed and gives the channel back, in the port's
  SDK and in the framework. Don't use the channel after this.

A channel can be released and claimed again at any time while running. The frame buffer
does all of this for its own channel: see `frame_buf_config_dma` and
`frame_buf_dma_reinit` in `src/os/ic/displays/frame_buf.c`.

### Claims

The framework's claim is the one that counts. It is taken in `board_claim_dma_ch` and given
back in `dma_ch_release`, nowhere else. A port whose SDK keeps its own record is told
through `hal_dma_ch_claim` and `hal_dma_ch_release`, and can keep a channel from being
handed out at all with `hal_dma_ch_is_available` (the Pico SDK's own libraries claim DMA
channels for themselves). Activating a channel that isn't claimed is an error.

### Completion interrupts

There are more channels than interrupt lines, so lines are shared. `dma_ch_irq_enable`
turns on that channel's own request and, if it is the first channel on its line, the line
itself; `dma_ch_irq_disable` does the reverse and switches the line off with the last
channel. `dma->irq` is the line a channel is on, or NULL. Which line a channel uses is the
port's choice (`hal_dma_ch_get_irq_inst_num`); on the rp2 it is `channel % NUM_DMA_IRQS`.
The port's handler has to service every channel pending on the line.

`on_finished` is emitted when a transfer completes, `on_aborted` when it is stopped with
`dma_ch_abort`. Never both for one transfer.

### What a port provides for this

- `hal_dma_ch_abort`: abort, then the same peripheral clean-up as its completion interrupt.
- `hal_dma_ch_deactivate`: undo `hal_dma_ch_activate`. Must not give up any claim.
- `hal_dma_ch_release` (optional): give up the SDK's own claim, if it has one.
- `hal_dma_ch_claim`, `hal_dma_ch_is_available` (optional): see Claims.
- `hal_dma_ch_get_irq_inst_num`, `hal_dma_ch_irq_set_enabled`: see Completion interrupts.

Open items are in [TODO.md](../../../TODO.md) §13.
