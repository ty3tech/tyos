# io layer (`src/os/io`)

Generic drivers for on-chip peripherals. They call the port through the `hal_*` functions
declared in `src/os/hal`. This is a stub: only SPI, I2C, the DMA channel lifecycle and
storage are described so far.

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

## I2C

Source: [i2c.c](i2c.c), API in [inc/t3/io/i2c.h](inc/t3/io/i2c.h). The hardware side is in
the port (`hal_i2c_*`). For the rp2 port see
[src/ports/rp2/README.md](../../ports/rp2/README.md#i2c).

> Rewritten on 2026-12-03 to match the SPI layer. Master mode was checked on a Pico 2 the
> same day with an SSD1306 display at 400 kHz (`tests/display_test`). **Slave mode is not
> implemented**: the objects and `i2c_bus_activate_slave` exist, but no port can
> activate a bus as a slave yet, and a transfer on a slave bus returns
> `CODE_UNIMPLEMENTED` (TODO.md §9d).

### DMA

A DMA channel can send a buffer to an I2C device as one transaction: give the channel
a `DMA_PERIPH_I2C` destination with the `i2c_slave_t` as its id, a RAM source and
`DMA_WORD_SIZE_8`. The frame buffer does this for an I2C display when DMA is on in its
config. Only sending is supported.

Some ports can't feed the caller's bytes to their I2C hardware as they are and convert
them into working memory first (rp2: 2 bytes per byte, see the port's README).
`i2c_bus_dma_buf_size(bus, len)` says how much that takes, 0 if none. The port
allocates it once on first use and frees it with the bus, or the caller supplies it
with `i2c_bus_set_dma_buf(bus, buf, size)` before the first transfer.

A blocking call on a bus that has a DMA transfer running waits for it to finish, within
its own timeout. Checked on rp2 on 2026-12-04 with a logic analyzer (SSD1306 frames); see TODO.md §9d for
what is open.

### Objects

The same four as SPI, with the same roles:

| Object | What it is |
| --- | --- |
| `i2c_bus_t` | One hardware I2C instance. Owns the SCL and SDA pins, a stream, the bus config (clock speed) and a `local_device`. |
| `i2c_device_t` | Says whether a device is a master or a slave, and points to it. |
| `i2c_master_t` | The local instance running as a master. Has a list of slaves and one current `target`. |
| `i2c_slave_t` | A remote peripheral that the local master talks to, with its address. (Or the local instance running as a slave, once that exists.) |

### Setting up a master with one peripheral

```c
i2c_bus_t *bus = board_get_i2c(board, 0);

// scl and sda may be NULL: the bus then uses the port's default pins for the instance
i2c_bus_activate_master(bus, &master, scl, sda, I2C_MASTER_FLAG_AUTO_SET_TARGET);
// NULL device: one is allocated. NULL config: standard mode, 100 kHz
i2c_slave_init(&sensor, bus, NULL, 0x40, I2C_SLAVE_FLAG_NONE, "my_sensor", NULL);
i2c_master_add_slave(&master, &sensor);

i2c_slave_write(&sensor, data, len);                 // START, address, data, STOP
i2c_slave_write_read(&sensor, &reg, 1, value, 2);    // read a register (repeated START)
```

An I2C bus is usually shared by several devices. `i2c_bus_activate_master` on a bus
that the same master already runs returns `CODE_NO_CHANGE`, so each driver can ask for
the bus without knowing who came first. A driver that is handed a running bus adds its
slave to `bus->local_device.master`.

`i2c_slave_probe(&sensor)` says whether anything answers at the slave's address, and
`i2c_bus_scan(bus, found, max)` lists every address that answers. Both work by reading
one byte, because the hardware can't send an address with nothing after it.

### Where it differs from SPI, and why

| | SPI | I2C |
| --- | --- | --- |
| What identifies a slave | Its CS pin | Its 7-bit address (`i2c_slave_t.addr`) |
| Selecting | `spi_slave_select`, and the `AUTO_SELECT` and `AUTO_DESELECT` flags | Nothing to select. The address is part of every transfer. |
| Clock speed | Per slave. The bus is reconfigured when the target changes. | Per bus (`i2c_bus_t.config`): the lowest `config.baudrate` among the master's slaves. |
| Changing target | Reconfigures the bus, and has to mind CS | Only changes which address the next transfer uses |
| A transfer | Full duplex: `read_write` | A write, a read, or a write followed by a read (`write_read`) |
| Can a master's transfer fail? | No. It owns the clock. | Yes: `CODE_NACK` (no device at the address) or `CODE_TIMEOUT` |
| Chunking (`write_chunk_size`) | Splits a transfer | Not done, see below |

**Why the speed belongs to the bus.** Every device on an I2C bus listens to every
transfer to see whether it is being addressed, so the clock may never be faster than
the slowest device can follow. `i2c_master_add_slave`, `i2c_master_remove_slave` and
`i2c_slave_configure` recalculate it (`i2c_master_update_config`). A slave's
`config.baudrate` is that device's own limit, and defaults to 100 kHz. A driver that
knows its chip is faster says so in the config it passes to `i2c_slave_init`.

**Why a transfer is never split.** Each call is one transaction from START to STOP. Many
devices give the first byte after the address its own meaning (a register number, or
the SSD1306's control byte), so a write cut in two would be read as two messages.

### Moving data: one path, and the timeout

All of these end up in `__i2c_transfer`, which does one transaction through the port's
`hal_i2c_transfer`:

| Entry point | Talks to |
| --- | --- |
| `i2c_slave_write`, `i2c_slave_read`, `i2c_slave_write_read` | That slave. It is made the master's target first if it isn't, when the master has `I2C_MASTER_FLAG_AUTO_SET_TARGET`. Without the flag the call fails. |
| `i2c_bus_write`, `i2c_bus_read`, `i2c_bus_write_read`, and `bus->stream` | The master's current target. With no target set, and the flag set, a master with exactly one slave uses that one. |

They return the number of bytes moved, or a negative code. A count below what was asked
for means the device stopped acknowledging part way. The stream's `write` returns a
code, so there a short write is `CODE_TRUNCATED`.

A master can't decide not to wait, so the stream's `read_behavior` and `write_behavior`
change nothing except for one case: `STREAM_BEHAVIOR_BLOCK_WAIT` means no timeout.
Otherwise a transaction is given up after `bus->stream.cfg.timeout` (default
`I2C_DEF_TIMEOUT_MS`, 1 second) and returns `CODE_TIMEOUT`. That happens when a device
holds the clock low for too long, or when a line is stuck low or has no pull-up.

**Pull-ups.** Both lines are open drain and need pull-up resistors. The bus switches the
pins' internal pull-ups on when it is activated, as a fallback: they are weak, so a bus
that relies on them only works at low speed and with short wires.

Open work is in [TODO.md](../../../TODO.md) §9d.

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

## Storage

Source: [storage.c](storage.c), API in [inc/t3/io/storage.h](inc/t3/io/storage.h), types
and the driver interface in [../hal/inc/t3/hal/storage.h](../hal/inc/t3/hal/storage.h).
File systems are in [fs.c](fs.c). For the rp2 flash driver see
[src/ports/rp2/README.md](../../ports/rp2/README.md#flash). Open work is in
[TODO.md](../../../TODO.md) section 15.

Status (2026-12-17): the calls below were checked on the Pico 2 with `blktest` and by
formatting and mounting littlefs (see [Testing](#testing)). Streams
over storage (`storage_partition_stream_init`) and the fstab in `fs.c` are unfinished, and
the fstab is switched off (`CFG_IO_FS_FSTAB`).

### Objects

| Object | What it is |
| --- | --- |
| `storage_device_t` | One chip or card. Has a base address, a type (`FLASH_NOR`, `SDCARD`, ...), the sizes of its units and a list of partitions. |
| `storage_partition_t` | A fixed range of a device with a name and permissions (read, write, erase, execute, sync). All data access goes through a partition. |
| `storage_interface_t` | The driver, provided by the port: `read`, `write` (raw program), `erase`, `sync`. |
| `storage_addr_t` | A location: device, optional partition, and a pointer that is either absolute or relative. A relative address with a partition counts from the start of the partition, without one from the start of the device. |

A device names its units in `segment_sizes`: block, sector, page, byte. What matters for
writing are two numbers the interface reports: the **minimum write unit**
(`storage_interface_min_write_unit`, one page on flash unless the driver says otherwise)
and the **minimum erase unit** (`storage_interface_min_erase_unit`, one sector on flash).
On the Pico 2 these are 256 and 4096 bytes.

### Why flash needs two kinds of write

A flash bit can be programmed from 1 to 0. Only an erase sets it back to 1, and an erase
always covers a whole erase unit. Programming happens a page at a time. So "write these
10 bytes here" has no direct equivalent: if any of the bits has to go from 0 to 1, the
whole 4096-byte sector around them has to be erased and written again.

The storage layer therefore has two levels:

| Call | What it does | Who uses it |
| --- | --- | --- |
| `storage_partition_read`, `_read_from` | Read any range. | Everyone. |
| `storage_partition_erase` | Erase whole erase units. Offset and length must be multiples of the erase unit. | File systems. |
| `storage_partition_program` | Raw program. No erase. Offset and length must be multiples of the write unit. The range should be erased. | File systems. |
| `storage_partition_write_at`, `_write` | Write any range of any length. Does the erase when one is needed. | Code that keeps data outside a file system. |

All of them return the length on success and a negative `code_t` on failure, and all of
them check the range against the partition and the partition's permissions.

A file system (littlefs) erases a block itself and then programs into it bit by bit. It
must use the raw calls. If its program call went through `storage_partition_write_at`,
every small program would turn into an erase and rewrite of the block.

### What `storage_partition_write_at` does on flash

For each erase unit the range touches:

1. Read the whole unit into a ram buffer (one erase unit, taken from the heap for the
   duration of the call).
2. Compare with the new data. If nothing changes, skip the unit.
3. If some bit has to go from 0 to 1 (or the device is not NOR flash): erase the unit and
   program all of it back from the buffer.
4. Otherwise: program only the pages that hold new data, with no erase. NOR flash allows
   programming a page again as long as bits only go from 1 to 0.

On devices that are not flash it passes the write straight to the driver.

**It is not safe against power loss.** Between the erase and the program in step 3 the
old content of the unit exists only in ram. If power is lost there, the whole unit is
lost, including bytes that were not part of the write. Keep data that has to survive
that in a file system. A journal for raw writes is planned (TODO 15a).

It is also slow and wears the flash: every call that needs an erase costs one erase cycle
of the sector (a NOR sector is good for about 100,000). Do not call it in a loop for small
pieces: collect the data and write it once.

### File systems

`lfs_config_init` in [fs.c](fs.c) maps littlefs onto a partition: block size is the
device's primary unit (one sector), `prog_size` and `cache_size` are one page,
`read_size` is 16. `__lfs_prog` calls `storage_partition_program` and `__lfs_erase` calls
`storage_partition_erase`. littlefs does its own wear levelling and is safe against power
loss by design.

Files, checked on the Pico 2 with littlefs:

```c
fs_desc_t *file;
fs_open(fs, "/test.txt", FS_FLAG_WRITE | FS_FLAG_CREATE | FS_FLAG_TRUNCATE, &file);
fs_write(fs, file->hnd, "hello\n", 0, 6);   // returns 6, or a negative code_t
fs_close(fs, file->hnd);                    // the data is safe after the close

fs_open(fs, "/test.txt", FS_FLAG_READ, &file);
vlen_t n = fs_read(fs, file->hnd, buf, 0, sizeof(buf));   // bytes read, 0 at the end
fs_close(fs, file->hnd);
```

- The file system has to be mounted (`fs_mount`).
- `fs_read` and `fs_write` take the offset in the file on every call. A file opened with
  `FS_FLAG_APPEND` ignores it and writes at its end.
- The handle is only valid until `fs_close`. The `fs_desc_t` goes back to a pool then.
- `fs_stat` and `fs_move` are not checked yet.

Directories and paths, checked on the Pico 2 through the tsh commands (`mkdir`, `ls`,
`cd`, `rm`, `rmdir`), including after a reset:

```c
fs_mkdir(fs, "/a/b", true);                 // true: also creates /a, fine if it exists

fs_dir_entry_t entry;                       // name, size, attrs
fs_stat_path(fs, "/a/b", &entry);           // CODE_NOT_FOUND if there is no such path
bool is_dir = has_flags(entry.attrs, FS_ATTR_DIRECTORY);

fs_desc_t *dir;
fs_open(fs, "/a", FS_FLAG_READ, &dir);
while (fs_read_dir(fs, dir->hnd, &entry) == CODE_SUCCESS) { ... }   // CODE_NO_DATA at the end
fs_close(fs, dir->hnd);

fs_remove_path(fs, "/a/b");                 // a file or an empty directory
```

- **Every path is absolute.** The file system has no current directory. tsh keeps one per
  session and resolves paths before it calls in here, see
  [the tsh README](../../modules/tsh/README.md).
- littlefs lists `.` and `..` as entries of every directory. Entries are not sorted.
- `fs_remove(fs, hnd)` closes the handle and then removes the path. Before 2026-12-17 it
  removed the path of a file that was still open in littlefs and leaked its handle.
- How littlefs errors come back: exists `CODE_DUPLICATE`, directory not empty
  `CODE_INVALID_OPERATION`, a file where a directory is needed `CODE_INVALID_TYPE`, a
  directory where a file is needed `CODE_INVALID_TARGET`, no space `CODE_OVERFLOW`,
  name too long `CODE_INVALID_PATH`. There are no codes of their own for these yet.

At boot, with `CFG_IO_FS_AUTOMOUNT` set, `__initialize_fs` tries to mount littlefs on
every partition.

### What a driver has to provide

The contract is written out above `storage_interface_t` in
[../hal/inc/t3/hal/storage.h](../hal/inc/t3/hal/storage.h). In short: `write` is a raw
program with no erase, `write` and `erase` get aligned ranges and return when the data is
on the device, both must either be safe with other cores running or fail, and the driver
copes with a source buffer it can't read during the operation.

### Testing

`blktest --force` in tsh ([src/modules/tsh/fs/blktest.c](../../modules/tsh/fs/blktest.c))
erases and overwrites the last two erase units of the first writable partition and checks
erase, raw program, the calls that must be refused, and `write_at` inside a page, into an
erased area and across two erase units. It leaves a run counter in the last page and
reports the counter of the previous run, which shows that data survived a reset. Do not
run it on a partition whose file system uses those last two units.

For files, in tsh:

```
format -p 1                   (once: makes an empty littlefs on partition 1, STOR)
mount -p 1                    (after every reset)
echo "hello world" > /test.txt
echo second >> /test.txt
cat /test.txt
```

`echo` and `cat` are in [src/modules/tsh/fs/](../../modules/tsh/fs/). `>` and `>>` are
arguments of `echo` (tsh has no redirection), so they need a space on each side. tsh
echoes what is typed and takes CR, LF or CR LF as enter. Command output is on the cli port (UART1), the log on
UART0. `help` lists the commands, see [docs/cli-commands.md](../../../docs/cli-commands.md).

