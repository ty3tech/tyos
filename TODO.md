# tyos TODO

Collected from a codebase review on 2026-11-16. This is a working list, not the
permanent tracker. Move items into issues or a project board as they get picked up.

---

## 0. Urgent

- [ ] **Revoke the Home Assistant token in `CMakePresets.json`.** `HA_API_TOKEN` was
      committed in `dfceed04` and that commit is on GitHub. Revoke and replace it in
      Home Assistant (Profile → Security → Long-lived access tokens), then remove it from
      the file. Deleting it from the file doesn't remove it from git history.
- [ ] Commit the staged `src/lib/berry` removal. It was a submodule with no `.gitmodules`
      entry, which broke every `git submodule` command.
- [ ] Point the `tools/py/ty3` submodule at the latest commit (`git add tools/py/ty3`).
      tyos records `be02703`; `48e8771` (= origin/main) is checked out.

---

## 1. Build system

### 1a. Small fixes (do first)

- [ ] The shell tools and cmake find env files differently. `tools/sh/utils/env.sh`
      searched the whole tree for `*.env`, and with more than one hit it never returned:
      a `while` around the loop that collects them tested a directory with `-f`, so it
      ran forever and grew until memory was gone (a configure hung at `post_config` for
      20 minutes on 2026-12-18, set off by a second env file and then by a copy in
      `__bak/`). Fixed: one pass, only the given directory, in name order, like
      `load_env_files` in cmake. Still open: there are two loaders to keep in step, and
      a later `*.env` file in the repo root silently overrides `tyos.env`.
- [ ] **Stop reporting failed builds as successful.** `tools/sh/build.sh` and
      `build_os.sh` save cmake's output in `$(...)` and never check its exit code.
      `parse_build_output`, used by `build_os.sh`, only looks at memory usage, so a
      compile error prints "succeeded". Stream the output (tee it to a log file) and stop
      on a non-zero exit.
      **This cost a week (found 2026-11-18):** every build from 12 Nov 16:00 failed to
      compile `src/os/io/spi.c`, so `build/src/tyos.elf` was never relinked and the board
      kept running the 12 Nov image while the source moved on.
- [ ] **Stop rewriting `src/os/core/mem.c` and building twice.** In `build_os.sh`,
      `parse_build_output` writes the static RAM/flash sizes into a tracked source file
      and forces a rebuild. Read linker symbols at runtime instead (`__bss_end__`,
      `__end__`, `__HeapLimit`, `__flash_binary_end` in the pico-sdk linker scripts).
      Every configure also resets both constants to 0: `src/CMakeLists.txt` runs the
      Python `post_build` step, which calls `update_mem_usage()` with no sizes.
- [ ] `tools/cmake/t3.cmake:13` calls `error(...)` before that function is defined. If
      `TYOS_DIR` and `T3_DIR` are missing from the environment, configure stops with
      `Unknown CMake command "error"` instead of the intended message.
- [ ] **Merge `build.sh` and `build_os.sh`.** VSCode's "Build TYOS" task runs
      `build.sh`, which configures with `--preset` and doesn't update `mem.c`.
      `build_os.sh` configures without a preset and does update `mem.c`, and nothing in
      the repo calls it.
- [ ] CMake runs every Python step through `tools/sh/py_cmd.sh`, which sources
      `__init__.sh` and `~/.bashrc`. So a configure depends on your shell setup. Call
      the Python tools directly.
- [ ] **Make `tyos.env` a configure dependency.** Add it to `CMAKE_CONFIGURE_DEPENDS`, and
      later the module yaml files too. Today `build.sh` only configures when
      `CMakeCache.txt` is missing, so changing the board or modules needs a manual clean.
- [ ] `t3_find_var` (`tools/cmake/utils.cmake`) lets environment variables override `-D`
      cache values. Reverse that, or document it.
- [ ] **PIO headers:** they're generated after the main build, and the staleness check in
      `tools/py/tyos/rp2/pio.py:24,41` compares a file's mtime to itself, so it never
      fires (it only works because of `-f`). Replace it with the pico-sdk's
      `pico_generate_pio_header()`.
- [ ] `src/CMakeLists.txt:185` writes the caps list into the `.resx` file (copy-paste bug).
- [ ] `src/ports/rp2/rp2_init.cmake` calls `pico_sdk_init()` while `init.cmake` is
      included, i.e. before `project()`. The pico-sdk docs call it after `project()`.
      Check this.
- [ ] `env.cmake` `load_env_file` skips any line containing `#`, so `KEY=val # comment`
      is lost silently.
- [ ] Move machine-specific presets (`t3`, `xps`, `argon`, `cinco`, all keyed by hostname)
      into a gitignored `CMakeUserPresets.json`.
- [ ] Remove the hard-coded paths: `STK_PATH` in `tools/cmake/t3.cmake` and `T3_DIR` in
      `tools/sh/setup_env.sh`.
- [ ] `tools/sh/aptdeps.sh` comes from another project ("beget"). Replace or remove it.
- [ ] `rp2_flash.sh` hard-codes `interface/cmsis-dap.cfg` and ignores
      `TYOS_OPENOCD_INTERFACE`, which `__init__.sh` sets per preset.

### 1b. Direction

- [ ] **Python is the single CLI entry point**, e.g.
      `tyos build --board pico2 --module spi_loopback`, plus `flash`, `monitor` and `new`.
      It works on Windows without WSL, and the VSCode extension calls it.
- [ ] **Resolve everything before CMake runs.** Python works out port, board, modules,
      caps and merged config, writes one generated `.cmake` file and the config header,
      and then calls CMake with explicit arguments. No more Python calls in the middle of
      configure (`pre_config`, `post_config`, `pre_build`).
- [ ] **CMake only describes targets:** sources, include dirs, defines, linking and
      toolchain. No yaml parsing and no reading of env vars. Shrink `tools/cmake`
      (about 131 functions today); much of it works around CMake's variable scoping.
- [ ] **Shell scripts become one-line wrappers around the Python CLI, or disappear.**
- [ ] **One build directory per target** (e.g. `build/rp2pico2-spi_loopback/`), with all
      generated files inside it. Today they're written into the source tree:
      `src/common/inc/t3_config_generated.h`, `tools/cmake/__generated`,
      `cmake/__generated` and `config/caps.out.yaml`.
- [ ] **Framework as a library; each port owns the entry point.** The framework exports
      CMake targets (`t3::core`, `t3::io`, …) and never calls `project()`. Each port has
      a small top-level project that sets up its SDK the SDK's way and links them.
      MicroPython's ports are a good reference.
  - [ ] rp2: `pico_sdk_init()` plus the framework libraries.
  - [ ] esp32: finish the IDF-as-library path (`include(idf.cmake)` +
        `idf_build_process`). Linking the `idf::` targets and `idf_build_executable` are
        commented out in `esp32_init.cmake`. The alternative is to let `idf.py` own the
        build and wrap tyos as an IDF component.
- [ ] **Make port hooks navigable.** `port_invoke(x)` calls `${HAL_TARGET}_x` by
      building the name from a string, so no IDE can follow it. If hooks stay, list them
      all in one documented file with empty default implementations.
- [ ] **Target selection:** a project file (replacing `tyos.env`) names the board and the
      modules. A module can optionally limit which ports or boards it supports. The CLI
      checks module requirements against board caps before building.
- [ ] **Debuggability:** print the resolved build plan before building (board, port,
      modules, caps, and where each config value came from). Save it in the build dir
      and add `--dry-run`.
- [ ] **Port decay:** a smoke build (e.g. `blink`) for every supported board, in CI or
      via `tyos build --all-boards`. Mark unmaintained ports as unsupported so they fail
      clearly.

---

## 2. Namespaces and layering (`src/common`, `src/os`)

Workaround for now: build everything as one binary.

- [ ] **Decide what `common` means.** Recommended: types, enums, macros, config and
      `static inline` only, with every function prototype living in the layer that
      defines it. The alternative is a self-contained library where everything
      declared in `common` is also defined there.
- [ ] Today `common` declares about 200 functions that it doesn't define. Containers,
      component log, `datatype_*`, `debug/info/error`, `code_to_string` and `hal_nop`
      are defined in core or hal. `add_startup_task` is defined in `sys/kernel.c`.
- [ ] `common/inc/t3/time.h` includes `t3/core.h`, which includes `t3/hal/core.h`, so
      including `common` pulls in core and hal.
- [ ] **Naming:** `t3/atomic.h` (types) vs `t3/core/atomic.h` (API) reads backwards. Make
      each header's role visible in its path, e.g. `t3/types/…` or a `_types.h` suffix.
- [ ] Fix the includes that point the wrong way (if the CMake add order is the intended
      layering): core→sys, io→sys, gui→ic, gui→audio, audio→ic, audio→sys. Also hal↔core
      include each other.
- [ ] Add a script or CI check that enforces the include direction.

---

## 3. Ports

- [ ] Settle how fine-grained ports are. Recommended: a **port = MCU family**, meaning
      whatever owns the toolchain, startup, linker script and vendor SDK (rp2, esp32,
      stm32). Chip variants are subdirectories, and boards are yaml with inheritance.
- [ ] **CPU architecture layer** (`ports/arm/cortex_m`, later RISC-V), selected by the
      board yaml's `cpu:` key and written against CMSIS, which the pico-sdk and STM32
      SDKs both ship. It covers context switch/PendSV, fault decoding, NVIC, SysTick,
      critical sections, barriers/WFI and the cycle counter. Candidates to move:
      `rp2/src/thread.c`, `print_exception.c`, the NVIC code in `rp2040_irq.c`.
- [ ] **Real stack unwind for error reports and faults** (idea, not started). The
      error trace in `handle_error_code` (docs/result-codes.md) only shows functions
      that pass an error on through a `try` macro. For every frame: build with
      `-funwind-tables` (the image has none today, `.ARM.exidx` is 8 bytes), walk
      them with libgcc's `_Unwind_Backtrace`, print the addresses, and resolve them
      on the host with `addr2line` against the ELF (a script the VSCode extension
      can call too). Belongs in the arch layer above; behind a config flag because of
      the flash it costs (not measured). Most useful for hard faults.
- [ ] Peripherals stay in the vendor port. On-chip radios belong to the port; drivers we
      write ourselves for external radio chips go in `os/ic`.
- [ ] `DIVIDER` is listed as a cap for RP2350 (`rp2xxx.yaml`, `t3_board_rp2350.yaml`),
      but RP2350 has no SIO hardware divider.

---

## 4. Scheduler and preemptive context switching

- [ ] Implement real preemption. The scheduler and the processor/process split exist but
      never interrupt running code. `SYS_THREAD` is off on both rp2 chips.
- [ ] Replace `ports/rp2/src/thread.c`, a borrowed FreeRTOS-RP2040 placeholder. It's
      Cortex-M0+ only, saves the SIO divider, and doesn't save the FPU registers needed
      on M33. Needs separate ARMv6-M and ARMv8-M+FPU versions, and maybe RISC-V/Hazard3
      on RP2350. Belongs in the arch layer (§3).
- [ ] Once preemption works, consider running each module in its own process
      (`module_reg_t` already has `proc` and `requested_core`).

---

## 5. Third-party libraries (`src/lib`)

Goal: `src/lib` is third-party only, kept separate from and independent of the framework.

- [ ] **Standard layout:** a wrapper directory holding the framework glue and config, with
      the untouched upstream submodule inside it, as `lvgl/` and `mcufont/` already do.
- [ ] **Explore patches instead of forks.** Keep a patch series in
      `src/lib/<name>/patches/` and apply it to the untouched submodule at setup or build
      time (`git apply` or CMake `PATCH_COMMAND`). Prefer small patches that add a hook
      (e.g. `#ifdef LIB_USER_CONFIG #include LIB_USER_CONFIG #endif`) over patches that
      rewrite logic.
- [ ] Prefer a library's own config hooks (`NK_*`, `lv_conf.h`, `lwipopts.h`,
      `LFS_CONFIG`, `zconf.h`). Map types in the glue code; libraries must not include
      `t3_common.h`.
- [ ] Move `src/lib/shared` (fft, hash, gui) into the framework. It's framework code, an
      interface with switchable backends. Choose the backend through config instead of
      the hard-coded `FFT_IMPL_KISSFFT 1`.
- [ ] nuklear (`src/os/gui/nuklear`): the `.c` files look like stock upstream, with
      integration through the `nuklear.h` shim and `__nuklear_overrides.h`. Diff against
      upstream, then probably turn it back into a submodule plus glue.
- [ ] zlib submodule: it's checked out at `e490427` instead of the recorded `5a82f71`,
      and `contrib/` was deleted in its working tree. Exclude `contrib/` in CMake instead.
- [ ] Record where each copied-in library came from (upstream URL, version/commit,
      license, local changes): binn, ccan_json, hashit, ht, kissfft, nanoprintf,
      pocketfft, spectrum, utf8proc.
- [ ] Remove the stale `.gitmodules` entry for `tools/py/tyos/utils`, which isn't in the
      index.
- [ ] (Future) Revisit Berry as a scripting engine.

---

## 6. Modules (`src/modules`)

Vision: `t3_mod.yaml` is the single source of truth for a module, working like ESPHome
yaml as the module's front end (components, IO requirements, config, resources), with C
code-behind files implementing it. Caps are worked out automatically, never chosen by hand.

- [ ] Obsolete modules were removed on 2026-12-18 (`archive`, `digihell`, `menu`, `rando`,
      `sensortive`, `examples/*`; they are in the git history). Kept: `tsh` and `tests/`.
      Known to be worth keeping working, update these first: `tsh`, `tests/display_test`,
      `tests/spi_loopback`, `tests/cli_table_test`. The other tests (`blink`,
      `comm_rx_test`, `comm_tx_test`, `gui_test`, `rf_test`, `snx4_test`, `wifi`,
      `unit_test`) are probably rotten: go through them, update or remove. Bring what
      stays onto the `tyos_mod_create` template layout (see `tests/spi_loopback`).
- [ ] Generate `caps.cmake` and `resx.cmake` from `t3_mod.yaml`, or drop them. They
      currently disagree: `display_test` lists 2 fonts in its yaml and 6 in CMake, and its
      caps lists differ. `IO_IRQ` is listed twice.
- [ ] **Infer caps:** each component (driver, IO type, …) declares its own dependencies,
      similar to ESPHome's `DEPENDENCIES`/`AUTO_LOAD`. A module's caps are then everything
      its components depend on, directly or indirectly. Builds on
      `tools/py/tyos/component.py`.
- [ ] Generate `module_requirement_t` arrays and pin assignments from the yaml.
- [ ] Use one registration style (`STARTUP_TASK`). Remove the stale "registered twice"
      comments, since `module_register` already rejects duplicate IDs.
- [ ] Use one module ID naming scheme: `MOD_ID_X_VAL` vs `ID_MOD_X_VAL`.
- [ ] Remove the leftover module files: `reqs.yaml` and `t3mod.json` (e.g. `tests/blink`).
- [ ] **Test runner module (nice to have, needs design).** One module that is only the
      runner: based on config and the other modules in the build, it picks up every
      included test and runs them the same way, with one result format. Adding a test
      should be as quick as it became in `tests/display_test`. Starting points:
      `tests/cli_table_test` (a `CHECK` macro, pass/fail counts, output captured through
      a stream and checked) and the older `tests/unit_test` (a `unit_test_t` result
      struct, coroutine runners). Things to decide: how a test registers itself, how
      tests that need hardware or wiring are selected, whether results are also
      machine-readable for a script on the PC, and whether the same tests can be built
      for the PC.
      Direction (2026-12-18): tests become "units", separate from what runs them, with
      two runners: a text one (the idea behind `unit_test`) and a graphical one (what
      `display_test` is). **Design it after processes v1 (§16), not before:** a test is
      then a program with an exit code and a text stream, started by name from tsh or
      from a runner, and the hosted port can run the ones that need no hardware on the
      PC. Until then keep one module per test and only keep the four above working.
- [ ] `tests/unit_test` no longer links: it calls `def_log()`, which is declared in
      `t3/core/log.h` but has no implementation (it is commented out in `log.c`).
      `def_log_stream()` is the same. A test that wants to write raw text next to the
      log has no way to get at the log's stream; `cli_table_test` logs line by line
      for that reason.
- [ ] `CFG_IO_INIT_UART_PINS` defaults to `true`, so on the rp2 a module that doesn't set
      it to `false` (or take over UART 0 itself, as `tsh` does) loses its log when the
      board's pins are initialised: GPIO0/1 become plain GPIO and the sdk's stdio UART
      goes quiet after about 400 bytes of boot log. Either default it to `false`, or
      have the port keep the pins its log uses.
- [ ] A second build directory can't be used for a second module today: `tyos.env`
      wins over an `INCLUDE_MODULES` set in the shell, and
      `src/common/inc/t3_config_generated.h` is shared, so configuring one build changes
      the config the other one compiles with (see §1, one build directory per target).
- [ ] **Module selection** must not depend on the IDE. It should come from a project/env
      file read by the CLI (§1b); the VSCode `t3.modulesIncluded` setting can point to
      that file. Document how external modules (`INCLUDE_MODULES=../gtrpal`) work.

---

## 7. Repo housekeeping

- [ ] Remove the stray `~/` directory at the repo root. It tracks an empty
      `~/.config/Code/User/settings.json`. Use `git rm -r -- './~'`. **Never run an
      unquoted `rm -rf ~`.**
- [ ] `cmake_minimum_required(VERSION ${CMAKE_VERSION})` in the root `CMakeLists.txt` is
      a no-op. Pin a real minimum (the presets say 3.23).
- [ ] The top-level `cmake/` directory (per-port init files, toolchains, and a
      `__generated/` folder from 2024) isn't referenced by the current build. The live
      equivalents are in `tools/cmake/` and `src/ports/<port>/`. Archive or delete it.
- [ ] Clear out the `__bak` directories and `*.bak` files (e.g. `cmake/avr/*.bak*.cmake`,
      `src/ports/avr8/*.bak`), since git already keeps history.

---

## 8. Documentation

- [ ] README (first draft written 2026-11-16).
- [x] `docs/README.md`: where docs live, and conventions.
- [x] `docs/build-system.md`: how the current build works (2026-11-16).
- [ ] **Architecture:** the namespace layering rules, what goes in `common` vs `core`,
      and the include-direction rules.
- [ ] **Port guide:** what a port must provide, the full list of build hooks, the board
      yaml format, the caps list, and how to add a board.
- [ ] **Module guide:** writing a module, the `t3_mod.yaml` reference, the lifecycle,
      hardware requirements, and external modules.
- [ ] **Config and caps reference:** how `config.in.yaml`, port, board and module config
      are merged; `CFG_*` naming; `OS_CAPS()` / `HAL_CAPS()`.
- [ ] **Getting started per port:** toolchain, probe, flashing and serial monitor.

---

## 9. IO: SPI, I2C, IRQ and GPIO

Found on 2026-11-17 and 18 while tracing `tests/spi_loopback` (slave never receives).
Background and the full trace are in
[docs/notes/2026-11-17-spi-loopback.txt](docs/notes/2026-11-17-spi-loopback.txt). How rp2
SPI works now is in [src/ports/rp2/README.md](src/ports/rp2/README.md#spi).

### 9a. SPI

`spi_loopback` passed on hardware on 2026-11-18 (Pico 2, reported by Tye): master to
slave, mode 3, data matches, and the receive interrupt raises its events. That run had
the master's CS driven by the SPI block.

Later that day chip select was changed to the rules in
[src/os/io/README.md](src/os/io/README.md#chip-select-and-transfers): CS is a plain GPIO,
`spi_master_set_target` no longer asserts it, and every transfer runs between
`spi_slave_begin_transfer` and `spi_slave_end_transfer`. `spi_loopback` passed again on
hardware with that version (reported by Tye).

On 2026-11-20 the generic SPI logic moved out of the rp2 port (Tye's goal; sections 13
and 14 of the notes). One function in `src/os/io/spi.c` now does every transfer, the
stream functions are generic, the port provides four hardware calls that never wait, and
whether a call waits is read from the bus stream's config
([src/os/io/README.md](src/os/io/README.md#moving-data-one-path-and-whether-a-call-waits)).
The `bool blocking` arguments are gone. `spi_loopback` passed on hardware with this
version the same day (reported by Tye): master writes through the stream and through
`spi_bus_write`, slave reads through `stream_read` and `spi_bus_read` with
`STREAM_BEHAVIOR_AVAILABLE`.

Still open:

- [ ] **SPI paths that have never run on hardware:** a master read, the stream's byte
      functions, the waiting behaviours on a slave (`BLOCK_TIMEOUT`, `BLOCK_WAIT`,
      `ALL_OR_NOTHING`), and any write on a slave bus. Extend `spi_loopback` to cover
      them, starting with the slave replying to the master.
- [ ] **Move the slave receive buffer into the generic layer** (the part of the
      refactor that was left out). It is a flat 128-byte array in the rp2 port, shifted
      on partial reads, behind `hal_spi_slave_take_rx`. It should be a ring buffer owned
      by the bus, with the port's interrupt handler only pushing bytes. Blocked on an
      interrupt-safe critical section for generic code (§9b).
- [ ] The blocking waits in `__spi_local_read` and `__spi_local_write` spin. Call
      `yield()` once that is known to be safe from every context they run in.
- [ ] Dormant ports (esp32 has prototypes only) need the four new HAL calls in place
      of `hal_spi_write`, `hal_spi_read` and `hal_spi_read_write`.
- [ ] `spi_slave_select(…, true, …)` without `SPI_MASTER_FLAG_AUTO_SET_TARGET` asserts CS
      even when the slave is not the master's target (the bus may be configured for
      another device). Decide whether that should fail. There is a question in the code.
- [ ] `stream_init` (`src/os/core/stream.c`) reads `cfg->owner` after handling
      `cfg == NULL`, so `stream_init(&s, NULL)` (as `__spi_reset` calls it) reads
      through a NULL pointer.
- [ ] **Pins are routed to the SPI block before the block is set up.**
      `__spi_bus_activate` sets the pin functions and then calls `hal_spi_activate`. On
      rp2 a slave is briefly an enabled master in between `spi_init` and `spi_set_slave`
      (well under a microsecond), with its SCK and CS pins already connected. Set up the
      block first and route the pins last, as the pico-sdk examples do.
- [ ] `__spi_bus_activate` sets a direction on each pin by signal name. On rp2 that is
      ignored once the pin has the SPI function, but another port may act on it. Decide
      whether direction belongs in the generic code or the port.
- [ ] **Slave to master is untested.** The call now exists: a write on a slave bus
      (`spi_bus_write`, or the stream) queues bytes with `hal_spi_slave_load_tx` and
      follows `write_behavior`. Extend `spi_loopback` to have the slave reply. The only
      queue is the 8-entry hardware FIFO, so a longer reply needs a software transmit
      queue and the TX interrupt.
- [ ] **The bus lock covers one transfer, not a whole select…deselect transaction.**
      Another thread could use the bus between two transfers that share one CS
      assertion. Also, `CFG_IO_SPI_ATOMIC_OPS` and `CFG_CORE_STREAM_ATOMIC_OPS` are not
      defined anywhere, and the code under them in `src/os/io/spi.c` can't compile
      (`__spi_stream_begin_op` uses `self->target`, which `spi_bus_t` doesn't have).
- [ ] **The SPI serial interface (`spi_serial_interface_t`) is unused and has bugs.** Its
      write passes the caller's buffer as the read buffer too, so the data just sent is
      overwritten with whatever was clocked in. In master mode its read and write never
      assert a CS, and its `select` does nothing. Fix or remove before anything uses it.
- [ ] A device that needs CS held low all the time has no option for it yet. Today the
      caller selects it once and never deselects. Add a per-slave flag if a display
      needs it.
- [ ] `__spi_slave_select` logs `self->inst_num` with `%d`, but it is a struct
      (`spi_slave_inst_num_t`). `spi_slave_select(…, false, …)` returns
      `CODE_ACCESS_DENIED` for a slave that isn't the current target, where "nothing to
      do" would fit better.
- [ ] `spi_slave_init` takes the slave index from the master's list but never adds the
      slave to it. Its NULL-device branch can't be reached.
- [ ] **Callers on the old SPI API.** The gtrpal app still calls
      `spi_bus_activate_master_mode`, `spi_bus_add_slave` and `spi_slave_init` with the
      old argument order. (`display_mgr.c` and `tests/display_test/simple_st7789.c` were
      ported in `27d40ad6` and `667edd55`, and the `display_test` build compiles.)

### 9b. IRQ

- [ ] `hal_irq_set_priority` (`src/ports/rp2/src/irq.c`) never sets a priority: it
      returns early unless the validator returns `CODE_UNHANDLED`, and the validator
      returns `CODE_SUCCESS`. The priority is also inverted more than once
      (`hal_irq_init`, `hal_irq_enable`, `hal_irq_set_priority`).
- [ ] `irq_ctrl_set_irq_active` (`src/os/io/irq.c`) uses the IRQ number as a bit mask
      instead of `1 << n`, and `irq_mask_t` is 32 bits while RP2350 has 52 IRQs.
- [ ] **IRQ-active tracking is global, but interrupts are per core.** `__irq_stack` and
      `active_irqs` (`src/os/io/irq.c`) are shared by both cores, so an interrupt on
      core 1 that overlaps one on core 0 breaks the "top of stack is me" check in
      `irq_end_active`. Found 2026-12-10: core 1 had GPIO1 (uart0 rx) edge interrupts
      enabled by mistake (fixed in `src/ports/rp2/src/cpu.c`), so every received byte ran
      IRQ 21 on core 1 against IRQ 33 on core 0. Keep the stack and mask per core
      (`CPU_CORE_CURRENT`). Masking interrupts or taking a fresh spin lock per call (what
      a transient `atomic_op_t` does on rp2) does not exclude the other core.
- [ ] `irq_begin_active` / `irq_end_active` return early on a failed check and leave the
      stack unbalanced, and `__gpio_irq_handler` (`src/ports/rp2/src/io.c`) returns
      without `irq_end_active` when its `MALLOC` fails. One slip leaves a stale entry
      that every later interrupt trips over.
- [ ] All GPIO pins share one `irq_t` (the IO_BANK0 line) and `board_get_irq_type`
      overwrites its `sub_inst_num` on every lookup, so `irq_enable` on it enables
      whichever pin was looked up last, with default edge events. GPIO interrupts need
      per-pin state. Also on rp2 a GPIO interrupt is enabled for the calling core only.
- [ ] `hal_irq_enable` (rp2) has no case for `IRQ_TYPE_PROC`, so the SIO fifo enable in
      `__multicore_entry` (`src/ports/rp2/src/cpu.c`) fails as unimplemented. The line is
      only on where the pico-sdk lockout code enabled it, with the SDK's handler, so the
      `__coreN_sio_irq_handler` functions never run.
- [ ] `irq_event_t` is `unsigned char` but the IRQ event manager uses `HASHTABLE_KEY_INT`,
      which reads 4 bytes at the key pointer. Make the id an `int` or set the key size.
      `IRQ_EVENT_ERROR` has no value and is never registered.
- [ ] IRQ event subscribers run in interrupt context. Decide whether peripheral RX events
      should be queued by default (`CFG_IO_IRQ_ENQUEUE_EVENTS`).
- [ ] `hal_irq_disable` does nothing for SPI, so the SPI block's interrupt mask stays set
      after a disable (only the NVIC line is turned off).
- [ ] **There is no interrupt-safe critical section that generic code can use.**
      `hal_irq_disable_all` on rp2350 (`src/ports/rp2/src/rp2350/rp2350_irq.c`) writes 0
      to the NVIC set-enable register, which disables nothing (clearing needs the
      clear-enable register), saves only the first 32 of 52 interrupts, and can't be
      nested. `ring_buffer_t` (`src/os/core/bin.c`) updates shared length counters from
      both the writer and the reader, so it is not safe with an interrupt on one side;
      the rp2 UART uses it that way. Provide a small nestable "interrupts off / restore"
      pair in the HAL and use it for buffers shared with interrupt handlers.

### 9c. GPIO

- [ ] **Reading a pin reconfigures it.** `io_pin_get_value` and `hal_io_pin_read` switch
      an output pin to an input before reading. Reading back an output should use the
      last written value or the pad level without changing direction. (SPI chip select
      now avoids this by using `last_write_value`.)
- [ ] **Board init drives every unreserved GPIO low as an output**
      (`src/os/io/board.c:109`). Default to input (or leave untouched) until a pin is
      claimed. With jumpers between pins this can set two outputs against each other.
- [ ] The `last_value` property of `io_pin_t` is never assigned for normal pins, so
      `io_pin_toggle` calls a NULL function pointer.
- [ ] `io_pin_config_in` takes a pull (`io_pull_t`) as its third argument. Some callers
      pass `IO_DRIVE_DEFAULT`, which only works because both are 0.

### 9d. I2C

Rewritten on 2026-12-03 to match the SPI layer: `i2c_bus_t`, `i2c_device_t`,
`i2c_master_t`, `i2c_slave_t`, one stream per bus, one `hal_i2c_transfer` in the port.
How it works is in [src/os/io/README.md](src/os/io/README.md#i2c) and
[src/ports/rp2/README.md](src/ports/rp2/README.md#i2c). Master mode was checked on a
Pico 2 with an SSD1306 at 400 kHz (`tests/display_test`).

- [ ] **Slave mode.** `i2c_bus_activate_slave` and the local-slave form of `i2c_slave_t`
      exist, but `hal_i2c_activate` on rp2 returns `CODE_UNIMPLEMENTED` for a slave and
      `__i2c_transfer` does the same for a slave bus. It needs an interrupt handler in
      the port that collects what the remote master sends (`RX_FULL`, `RD_REQ`,
      `STOP_DET`), and HAL calls like SPI's `hal_spi_slave_rx_count`, `_take_rx` and
      `_load_tx`. Write the handler in the port: the SDK's `pico_i2c_slave` library
      exports `i2c_slave_init`, which clashes with ours.
- [ ] **Interrupt-driven transfers** (wanted, not started). A handler in the port that
      refills the block's 16-entry FIFO on `TX_EMPTY` and reports `STOP_DET` and
      `TX_ABRT`: a transfer that doesn't block, needs no second buffer and no DMA
      channel (about 65 to 130 interrupts for an SSD1306 frame). The same handler is
      what slave mode needs (item above), so do the two together. Then offer it to
      the frame buffer as an alternative to DMA.
- [ ] **DMA to an I2C device: what is left.** Written on 2026-12-03 and running on a
      Pico 2 (SSD1306 frames of 1025 bytes on I2C0 next to an ST7789 on SPI0 by DMA,
      no errors). Checked on the wire on 2026-12-04, 59 frames in a 3 s capture: each
      is one transaction of address + 1025 bytes with one STOP, every byte
      acknowledged, no clock stretching between bytes, 24.8 ms per frame. How it works is in
      [src/ports/rp2/README.md](src/ports/rp2/README.md#i2c). Not done or not tried:
      - The abort path (`rp2_i2c_dma_end` with `aborted`, the block's ABORT request)
        has never run. Try `dma_ch_abort` mid-frame. (The NACK report has: unplugging
        the display mid-frame logs it, 2026-12-04.)
      - `i2c_bus_set_dma_buf` (caller-supplied working buffer) has not been used.
      - A NACK is only logged, by the next user of the bus. The DMA channel still
        reports the transfer as finished, so the frame buffer counts the frame as
        drawn. Needs an error path from the port's "finished" to `dma_channel_t`.
      - `dma_tdlr` is left at 0, so the channel refills the FIFO one word at a time.
        That keeps up at 400 kHz. A higher level would only matter at higher speeds.
      - Reading by DMA is refused (`CODE_UNIMPLEMENTED`): it needs a second channel
        that writes one "read" command word per byte.
      - Other ports: esp32 and stm32 take plain bytes with a byte count, so they
        should need no working buffer (`hal_i2c_dma_buf_size` returns 0 by default).
- [ ] The timeout recovery in the rp2 port (`i2c_init` again after `PICO_ERROR_TIMEOUT`)
      has never run. Test it by holding SCL low during a transfer.
- [ ] No bus lock. SPI has `CFG_IO_SPI_ATOMIC_OPS` (which doesn't compile, §9a). Two
      contexts using one I2C bus can interleave between the "set target" and the
      transfer. Decide on one scheme for both buses.
- [ ] `__i2c_bus_activate` only warns when a pin can't be claimed, like the SPI bus.
      Decide for both whether that should fail the activation.
- [ ] 10-bit addresses, and the master code that high-speed mode (3.4 MHz) needs, are
      not supported. The rp2 port clamps the clock to 1 MHz.
- [ ] **Drivers ported without being built or run:** `ic/io/mpu6050.c` (it did not
      compile before this either: unbalanced `if_not_try(` from line 1791 on) and
      `ic/displays/tm1637.h`. Its register read and write now send the register number,
      which the old code left out. `ic/voltage/ina219.c` compiles against the new API
      (checked with `-fsyntax-only`) but has not been run, and
      `tests/rf_test/ina219_test` includes a `module.h` that doesn't exist.
- [ ] Out-of-tree apps that used `i2c_t`, `i2c_dev_t`, `i2c_activate` or `i2c_dev_init`
      need the same change as `display_mgr.c` got.
- [ ] No other port implements `hal_i2c_*`.
- [ ] `spi_device_init` (`src/os/io/spi.c`) calls `debug_name_setf` on a
      `debug_name_ref()` field, which is a pointer, not a buffer: it prints into
      whatever the pointer holds (address 0 for a fresh device, the master's or slave's
      name for a reused one). `i2c_device_init` leaves the name alone instead.

---

## 10. Displays

Found on 2026-11-23 by reading the path `tests/display_test` takes for an ST7789V2 on
SPI0 (76x284 panel, 4-line serial, pins in the module's `module.h`). Section 10a has since been checked on hardware; 10b and 10c have not. The build at `667edd55` compiles and links with
`display_test`, so the image being flashed matches the source.

The path, for reference: `display_test_init` → `display_mgr_add_display` →
`display_mgr_add_st7789v2_spi` → `__init_spi` (SPI master and slave) →
`st7789v2_spi4_init` → `display_init` (bus init, reset sequence, init sequence) → frame
buffer. Then each frame: `canvas_fill` → `frame_buf_write_to_display` →
`__display_set_addr_win` → `display_bus_write_data` → the SPI bus stream. With
`CFG_IC_DISPLAYS_DBUS_SPI_CS_BETWEEN_TRANSFERS` on (the default) the display bus sets
D/C, selects the slave, writes, and deselects, once per write. That part reads as
correct for the ST7789.

### 10a. ST7789V2 76x284 panel (Eastrising ER-TFTM2.25-1): state on 2026-11-25

Checked with a logic analyzer on SCK, CS, MOSI, RST and D/C during a boot of
`display_test` (Pico 2, frame buffer off, SPI at 1 MHz). What is on the wire is correct:
reset pulse (100 ms high, 100 ms low, 150 ms high), the init sequence byte for byte with
D/C low on commands and high on arguments, `SLPOUT`, 120 ms, `DISPON`, then per frame
`CASET 82..157`, `RASET 18..301`, `RAMWR` and 43168 data bytes. The backlight pin (GPIO7)
was driven high at that point, which on this module turns the light off (see below).

What the bring-up check (`tests/display_test/st7789_diag.c`) then showed, with a second
ST7789 module for comparison:

- **The module's BLK pin is active low**, the reverse of its datasheet ("High: backlight
  on"). Driven high the panel is almost black, driven low it is at full brightness (and
  looks washed out), left floating BLK sits at 2 to 2.5 V and the panel is in between.
- **The panel is not IPS**, so it shows true colours with inversion off. The second
  module is IPS and needs inversion on.

Both are now per-display settings (`display_config_t.backlight` and `.inversion`, see
[src/os/ic/displays/README.md](src/os/ic/displays/README.md)), and `display_test` sets
them for this module. Checked on the board through the debugger: inversion off,
backlight on PWM slice 3 B at 100 kHz with the pin held low, window at 82,18.
On the wire after a reset: the init sequence, `SLPOUT`, 120 ms, `DISPON`, then `INVOFF`
(0x20) as a command, then full frames of 43168 bytes to the same window.
Confirmed by eye on 2026-11-25: the colour fill test cycles through fully lit colours
on the normal `display_test` path.

Fixed:

- Window offsets were always 0 (`display_init` centred the panel before applying the
  resolution). Now worked out after the resolution, and `display_config_t` has an
  optional `win` for panels that aren't centred.
- CASET and RASET arguments went out low byte first (swapped branches from `667edd55`).
- **The SPI clock could not be lowered.** `display_bus_init` set a missing
  `params->serial_config` to the driver's own config (40 MHz), and the SPI init then
  copied that over the slave's config. Every "slower" setting tried in the driver was
  overwritten, and the bus ran at 37.5 MHz the whole time (seen on the analyzer). The
  default is removed: the slave's config is used unless the caller sets
  `bus_params.serial_config`.
- The SPI clock is a per-display setting, `display_config_t.bus_params.baudrate` (0 = the
  driver's rate, capped at the driver's `max_speed_hz`). The ST7789 driver is back at
  its controller maximum (40 MHz asked, 37.5 MHz actual on the rp2 with a 150 MHz
  peripheral clock; the next step up is 75 MHz, which is over the controller's limit).
  The 76x284 panel shows a clean picture at 37.5 MHz on the bench wiring (by eye;
  there is no MISO to read back).

Open:

- [ ] The blocking SPI write path is slow: at 37.5 MHz a 43168-byte frame should clock
      out in about 10 ms and takes 38.9 ms (0.9 us per byte, measured on CS). Look at
      the rp2 `hal_spi_transfer` write loop. With the frame buffer on DMA
      (`CFG_MOD_USE_DMA 1` in the test) the same frame takes 11.1 ms and the frame
      period is 13 ms, so DMA is the way to run a display until then.
- [ ] Frame buffer DMA runs on the 76x284 ST7789 (2026-11-25): a frame holds CS for
      11.1 ms, every frame, with D/C high and no clock outside CS. Fixed on the way:
      the rp2 DMA code selected the slave at the start of a transfer and never released
      it (`__dma_periph_finished` tested for a peripheral type that is never current),
      so CS stayed low until the next frame's first command. It now waits for the SPI
      to go idle and releases CS, and both ends go through `spi_slave_select`. Still
      open:
      - The I2C DMA path and `auto_update_dma` are untested.
      - A DMA frame doesn't take the bus (`__spi_bus_begin_op`), so with
        `CFG_IO_SPI_ATOMIC_OPS` a second device on the same bus isn't kept out while a
        frame is going. `spi_slave_begin_transfer`/`end_transfer` can't be used as they
        are: the end would run in the DMA interrupt.
      - The select, the idle wait and the release are generic and belong in
        `src/os/io/dma.c`, not in the rp2 port. That needs a HAL call for "SPI bus
        idle", which doesn't exist yet.
- [ ] **Frame buffer DMA "IRQ stops firing" (2026-11-30).** Root cause found the next day: see §12, the log lock masked all interrupts. The notes below are what was found before that, and the fixes still stand. Not reproduced on 11-30: watched without
      a debugger halt, the DMA interrupt fired for every frame over 9 minutes. What was
      found in the hung state the board was left in: the channel's `irq` was NULL, the
      DMA interrupt was off in the NVIC, `on_finished` had no subscribers, and the code
      was inside `frame_buf_dma_reinit`, called from the stuck-frame check in
      `display_test_update`. So the interrupt was dead because the recovery path had
      switched it off and not back on. Fixed since: `__dma_ch_reset` and two other
      `code_t` functions in `io/dma.c` had no `return`, so `dma_ch_deactivate` returned
      garbage and `frame_buf_config_dma` could bail out between disabling the interrupt
      and enabling it again; and a failed `set_addr_win` left the frame buffer locked
      for good. Still open:
      - `frame_buf_get_write_progress` returns 1.0 whenever a DMA write is not marked in
        progress, and the DMA count reaches 0 a moment before the interrupt handler has
        unlocked the buffer. The check in `display_test_update` treats the first
        "100 % and still locked" as a failure and reinitialises DMA, so it can fire on
        a healthy transfer. It should wait (a time or a few updates) before acting.
      - `frame_buf_dma_reinit` deactivates the channel, which releases its claim (in the
        framework and in the SDK), then carries on using the same channel unclaimed.
      - The build has all compiler warnings off. `-Wreturn-type` over io, displays, gui,
        sys, core, the rp2 port and display_test finds one more missing return, at
        `src/os/sys/scheduler.c:164`. Worth turning on as an error.
- [x] SPI displays whose driver never set a clock ran at the serial default of
      115200 Hz (an SSD1351 frame took 2.7 s). Fixed 2026-12-04 in the SPI path of
      `display_bus.c`: with no `serial_config` and no `bus_params.baudrate` from the
      caller, the slave gets the driver's `max_speed_hz`, as on I2C. Measured on the
      SSD1351: 33 ms per frame (about 7.8 MHz, the nearest rate under its 10 MHz
      limit). The ST7735 has not been run since.
- [ ] SSD1309 on SPI (Waveshare 2.42" OLED, SPI1, pins `DISPLAY_SPI1_*`): never seen
      showing a picture. Parked on 2026-12-04 until a second, known-good module is at
      hand, because the one on the bench is probably damaged:
      - D/C was shorted to ground by loose wire strands (fixed).
      - After that the wire is correct at 3.95 MHz: reset pulse, init sequence with D/C
        low, window commands, 1024-byte frames with D/C high.
      - The panel stays dark on 3.3 V and on 5 V from a lab supply, at low and full
        contrast, with both interface resistors in the SPI position.
      - It also stays dark in `ssd1309_diag.c`, which bit-bangs a reset, "display on"
        and "all pixels on" at 50 kHz with no display code at all (reported by the
        user; the diag's wire output was not captured).
      With a working module: run the diag first (`CFG_MOD_SSD1309_DIAG`), then the
      normal tests. Then check the orientation (`0xa1` + `0xc8` in the init sequence),
      add `set_rotation` like the SSD1306's, and tidy the init sequence (it turns all
      pixels on with `0xa5` at the start and leaves multiplex ratio and offset at
      their reset values). See "SSD1309 on SPI" in `src/os/ic/displays/README.md`.
- [ ] The `serial_config.byteorder` check in `__display_set_addr_win` still reads the
      driver's static config. The order is fixed by the controller, so it may not belong
      in the serial config at all.
- [ ] `simple_st7789.c` still writes to 0,0 with no offset.
- [ ] Pick a backlight level for this module. Full on looks washed out; the PWM is in
      place (`DISPLAY_ST7789_SPI0_BLK_LEVEL` in the test's `module.h`), so try values
      below 1.0. Also worth measuring what GPIO7 sinks when it holds BLK low: if BLK
      goes straight to the LED, that current is going through the pin.
- [ ] The panel flashes white for about a second at power-up. Cause: BLK is active low
      and board init drives every unclaimed GPIO low (§9c), so the light is on from
      board init until `display_init` takes the pin and turns it off. The display code
      can't fix that. It needs a pull-up on BLK, or a way for a board or module to
      say which level an unclaimed pin should rest at.
- [ ] `st7789_diag.c` hardcodes the BLK level and the inversion it ends on. It should
      take them from the `DISPLAY_ST7789_SPI0_BLK_ACTIVE` and `_INVERSION` settings.

### 10b. Common display code (will matter for the other displays)

Fixed on 2026-11-25 (the ST7789 path re-checked on the wire afterwards; the SSD1309 and
ST7735 parts are untested, there is no such display on the bench yet):

- The D/C level came from `pins_cad & mode`, which is only right for `DBUS_CAD_011`. It
  now reads the C, A or D bit of `pins_cad` (`__display_bus_dc_level`), so the SSD1309's
  `DBUS_CAD_001` gives low for arguments. `DBUS_MODE_RAW` no longer moves the pin.
- The ST7735 driver had no `.mode_change`, so D/C never went high. It has
  `DBUS_CAD_011` now.
- `display_init` used `init_args_data` after its block had ended.
- `__st7789v2_set_color_mode` had no `return` on its last path.

- [ ] Rotation: check the picture at each of 90, 180 and 270 by eye, with and without
      a frame buffer. Fixed on 2026-11-26: at rotation 90 a frame-buffer fill wrote out
      of bounds, because `canvas_fill` used the surface's unrotated rectangle while the
      frame buffer laid rows out with the rotated width. `drawing_surface_rotate` now
      keeps `surface->rect` up to date (the surface as it is drawn to), with the
      rotation-0 rectangle in `native_rect`, so the 71 places that read `surface->rect`
      are right without change. Checked on the 76x284 ST7789 at 90 through the
      debugger (display, frame buffer and canvas all 284x76, MADCTL MV and MY set) and
      by the tests running without errors. Then, by eye, the picture came out
      perpendicular to the panel: the ST7789 driver gave `display_init` the
      `set_rotation` that updates MADCTL in memory but doesn't send it, so the address
      window was rotated and the controller's scan was not. It now gets the sending
      one, and the MADCTL table counts from 0x00 at rotation 0 (what the init sequence
      sets): 00, 60, C0, A0. **Built on 2026-11-26, not flashed or seen yet.** A
      `display_reinit` puts MADCTL back to 0x00 and nothing re-sends the rotation.
      Not checked: the bytes on the wire, 180 and
      270, a rotation change at run time (the frame buffer and LVGL listen for
      `on_rotation_changed`, nothing else does), and a panel that isn't centred in the
      controller's RAM (`display_get_win_offset` assumes it is).
- [ ] `display_mgr`'s `__init_spi` creates the slave with `SPI_SLAVE_FLAG_NONE` and so
      depends on the display bus selecting it. With
      `CFG_IC_DISPLAYS_DBUS_SPI_CS_BETWEEN_TRANSFERS` off, `display_bus_write_data` is
      called outside a sequence (every pixel write) with nothing selecting the slave,
      and the transfer fails.
- [ ] The ST7735 driver still has its own backlight PWM code (always active high). Move
      it to the common backlight in `display.c` (`display_config_t.backlight`), as was
      done for the ST7789, and delete `backlight_pwm` from `st7735_t`.
- [ ] Only the ST7789 driver has `invert_on_seq`/`invert_off_seq`. Add them to the
      ST7735 (`INVON`/`INVOFF`) and the SSD13xx drivers (A7h/A6h) when each is brought
      up. Until then `display_config_t.inversion` fails `display_init` on those.
- [ ] `display_dispose` is an empty stub, so a display's backlight PWM output is never
      released.
- [ ] `io_pin_config_in(pin, ..., IO_PULL_NONE, ...)` leaves the pad's pull-down on (seen
      on GPIO7: PADS register still had PDE set). `IO_PULL_NONE` isn't one of the values
      the function passes on to `pull.set`.
- [ ] Display bus logging (`CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL`): at level 1 every
      byte written produces about four log lines, which sets the frame rate. The
      `data_str` buffer in `__display_bus_write_bytes` is too small for writes of 6 to 8
      bytes, and the level 2 code writes at `p - 1` while advancing `p` by the full
      length.

### 10c. `tests/display_test`

Fixed on 2026-11-25, checked on the 76x284 ST7789 with the frame buffer on DMA: flash
fill runs its 100 iterations, then pixel flood runs all 284 rows, then the shapes test
starts and runs at about 80 frames per second, with no errors in the log.

- The test index is bounds-checked against the test list (it was compared with the
  test type), wraps to the first test after the last, and a test that fails to start
  is reported. The `default:` case no longer frees the tester, which isn't heap memory.
- Each display has its own `display_t`, manager config and resolution (static arrays).
  All displays used to share one of each, and the resolution was a compound literal
  that had gone out of scope by the time it was read.
- `shapes_test_init` re-initialised `on_completed`, dropping the subscription that moves
  on to the next test.
- `DISPLAY_I2C_ADDR(n)` had displays 0 and 1 swapped.
- Flash fill cycled through 32 colours even on a 1-bit display, where only 2 are set.
- Pixel flood logged a line per pixel; it logs one per row.
- Rotation is a setting (`DISPLAY_ST7789_SPIn_ROTATION`) that goes to the manager's
  `rotation` field. SPI0 is at 90.

Open:

- [ ] The shapes test never emits `on_completed`, so the GUI and font tests after it in
      `DISPLAY_TESTS_AVAILABLE` are never reached. They also still use
      `display_test_mod.display`, which nothing initialises any more, and don't set
      `tester->update`. Untested since the tester structure was introduced.
- [ ] **Two displays at once** (`DISPLAY_COUNT 2`, ST7789 on SPI0 and SSD1306 on I2C0)
      ran through the whole test list repeatedly on 2026-12-03 without a fault. To get
      there the GUI and font tests' scenes moved from file-level variables into their
      contexts: the display that finished first disposed of the scene the other was
      still drawing, which ended in a hard fault. Still open:
      - Nuklear allows one context at a time (`nuklear_init` refuses a second), so the
        font test can't run on two displays at once. Measured on 2026-12-04 over 7
        minutes with DMA on: the two displays reach the font test within a second or
        two of each other on every round, so one of them is refused every time (8 of
        16 starts, the loser alternating). It is not a leak: the context is released
        each time the test that got it finishes (`__nuklear_dispose`). Options: have
        the tester wait and retry the same test when the start fails with
        `CODE_ALREADY_INITIALIZED`, or let nuklear hold one context per interface
        (`__nk_ctx` in `src/os/gui/nuklear.c` is a single global).
      - A font test that fails to start still has its `__dispose` run, which calls
        `gui_engine_dispose` on an engine that was never set up (one
        `scene is already set to (none)` warning each time). Harmless.
      - The font test's font rotation state and the shapes test's counters are still
        file-level and shared between displays. Harmless so far.
      - Without DMA the I2C display's frame is a blocking write of about 23 ms, which
        slows the SPI display too. With DMA (`CFG_MOD_USE_DMA 1`, §9d) it is not.
      - The SSD1306 renders, but the first look (2026-12-03) showed rows drawn as
        vertical strokes: the frame buffer packed 1-bit pixels 8 per byte side by
        side, and the controller has them on top of each other. Fixed in
        `frame_buf.c` (`__frame_buf_mono_index`), see "1-bit displays" in
        `src/os/ic/displays/README.md`. To confirm by eye: pixel flood fills row by
        row from the top left, and the picture is not mirrored or upside down (if it
        is, that is `0xa0`/`0xa1` and `0xc0`/`0xc8` in the init sequence).
      - 1-bit drawing without a frame buffer (`display_draw_px`, `display_fill_rect`)
        was corrected in the same change but has not been run: page range of the
        address window, byte order per addressing mode, buffer size of a partial
        fill, and a stack buffer that was used after its scope ended. No test
        selects that path at the moment (`px_flood.c` has the line commented out).
      - Page addressing mode is not implemented for 1-bit frame buffers.
- [ ] **I2C display plug and play: what is left.** Unplug and replug while running
      works (`display_is_connected`, `display_recover`, tried on the SSD1306 on
      2026-12-04, see `src/os/ic/displays/README.md`). Not covered: a display that is
      absent at boot (`display_mgr_add_display` fails when the probe at init gets no
      answer; it should add the display as lost instead), telling a different display
      at the same address from the one that was there, and unplugging only SDA or
      only SCL (may end in a timeout, see §9d).
- [ ] **Software rotation for 1-bit displays (90/270).** The SSD1306 family can flip
      columns and rows (0/180, done in `ssd1306.c`, `__ssd1306_set_rotation`; 180 not
      yet tried on hardware) but can't swap them. For 90/270 the frame buffer has to
      do it: the surface becomes height x width, and `__frame_buf_draw_px_alpha` and
      `__frame_buf_fill_rect` map the logical `(x, y)` to the physical one before
      `__frame_buf_mono_index` (a rect maps to a rect, so the page masks still work).
      The SSD1309 and SH1106 would use the same code. Drawing without a frame buffer
      would stay 0/180.
- [ ] `managed_display_config_t` has `rotation`, `resolution` and `color_mode`, and so
      does the `display_config` inside it. The manager copies the outer ones over the
      inner ones. One set should go.

---

## 11. GUI: canvas

### 11a. Floating-point canvas functions (`src/os/gui/canvasf.c`), added 2026-11-26

Every primitive and shape-struct function of the canvas has a float variant
(`canvas_draw_circlef`, `canvas_fill_shapef`, …) that converts its arguments and calls the
integer function. In relative mode (`CANVASF_MODE_REL`, the default) arguments are
fractions of the surface; in absolute mode they are pixels. The conversion rules are at
the top of `canvasf.c`. The `rel_shapes` test in `tests/display_test` draws a fixed layout
picture and then random shapes of every type with them; it ran 4500 shapes on the 76x284
ST7789 with no errors. **The picture has not been checked by eye.**

- [ ] Check the `rel_shapes` layout picture by eye: four tiles with no gap or overlap,
      a frame on the edge of the surface, a round circle touching the long edges, both
      diagonals.
- [ ] No float variants for text (`canvas_draw_text`, `canvas_draw_text_bounds`), the
      scissor, or `canvas_draw_border`. `canvas_xf_to_px` and friends cover placing
      text for now.
- [ ] Ellipses (added 2026-11-27: `canvas_draw_ellipse`, `canvas_fill_ellipse`, their
      shape and float variants). Drawn a row at a time; the outline was checked off the
      board for breaks over about 7000 size and thickness combinations, and `rel_shapes`
      draws them on the board without errors. Not yet checked by eye: the outline in
      the layout picture should touch the middle of all four edges.
- [ ] `canvas_draw_shape` casts a `SHAPE_SQUARE` to `rect2_t`, but a `square2_t` is a
      centre and a size. `canvas_fill_shape` has no case for squares, bounds or polygons.
      The float versions handle all of them; the integer ones should match.
- [ ] `round_rect2f_t` has one radius, `round_rect2_t` has one per corner.
- [ ] `BOUNDS2F` initialises `.size.width` and `.height`, but the size is a `vector2_t`
      with `x` and `y`. The macro can't compile as written.
- [ ] `canvas_draw_line_shape` has its horizontal and vertical cases swapped (equal x
      is a vertical line, and it calls `canvas_draw_hline` with a width of 1).
- [ ] Open question: `shape_type_t` and `shape_t` live in `core/shapes.h`, the shape
      structs in `math2d.h` and `math2df.h`. Decide whether the shape types move in with
      the structs or the structs move out to `shapes.h`.

---

## 12. Core: logging and locks

- [ ] **The global log lock is not taken** (`log_write`, `LOCK_SCOPE_GLOBAL`, which is the
      default). Until 2026-12-01 the code ended the lock on every log call without ever
      beginning it. On the rp2 that end is `critical_section_exit()`, which writes the
      critical section's saved interrupt state to PRIMASK. With no matching enter, the
      saved state was uninitialised heap memory, so whether interrupts survived the
      first log line depended on what the heap happened to hold. On the failing builds
      it held a function pointer (odd, because of the Thumb bit), and every interrupt
      on core 0 was masked from the first `debug()` in `__init_local_board` onwards:
      the DMA and timer interrupts sat pending and enabled and were never taken. That
      was the "DMA IRQ never fires" hang in `display_test`. The end without a begin is
      removed, so logging now runs with no lock, which is what it effectively did
      before. Decide how it should lock: a critical section would hold interrupts off
      for the whole blocking write of a line (milliseconds at 115200 baud), and a log
      call made from inside logging would find the lock already active.
- [ ] `hal_atomic_op_init` leaves `critical_section_t.save` uninitialised (it comes from
      `mem->alloc`). Harmless while every exit has an enter, but it is what turned the
      bug above into a random one.
- [ ] `hal_atomic_op_end` for a transient op with `ATOMIC_OP_FLAG_DISABLE_IRQ` compares
      the spin lock instance with `op->impl`, which in that mode holds the saved
      interrupt state. It would always fail and leave the lock held and interrupts
      off. Nothing sets that flag today.
- [ ] `hal_sys_tick_register` logs "failed to start alarm" in the branch where the alarm
      started.
- [ ] All compiler warnings are off. See §10a for the missing returns that got through.
- [ ] **Logging control needs a pass.** Many pieces exist to make logging configurable
      (component logs, per-writer config, thresholds, tags), but they are not tied
      together and there is no one place to set what is logged. Example: the component
      log of `timed_funcs.c` was never initialized until 2026-12-17, so it logged
      everything. Two more have the same gap: `__atomic_ops_log` in
      [atomic.c](src/os/core/atomic.c) is zeroed and never initialized, and
      `__timed_funcs_log` in [time.c](src/os/core/time.c) is a pointer that stays NULL
      because nothing calls `time_funcs_set_log`.
- [ ] **Components (idea, stubbed out for now).** Grow "component" into a wrapper or
      interface type, like `stream_t`, that encapsulates the functionality of an object
      so it can be used generically, and that can be defined in a data language (yaml
      or json). A module's definitions and initialization are then separate from its
      functionality. Ties in with the `t3_mod.yaml` vision in §6.

---

## 13. DMA channels: release and reuse at run time

Goal: a DMA channel (and what is attached to it) can be given back and taken again while
running. The lifecycle is described in [src/os/io/README.md](src/os/io/README.md).

State on 2026-12-01, after the rework. Checked on the 76x284 ST7789 with a temporary hook
in `display_test` that cycled four operations on the frame buffer's channel, 10 rounds,
no failures, frames and interrupts carrying on throughout:

1. `frame_buf_dma_reinit` (waits for the frame in flight, keeps the channel);
2. reconfigure without waiting, which aborts the frame in flight (all 10 were really
   mid-transfer);
3. stop using DMA: the channel is released, frames go out with the blocking write, and
   both the framework's and the SDK's claim are clear;
4. claim a free channel again.

Done in that rework:

- `dma_ch_deactivate` keeps the claim; the new `dma_ch_release` gives the channel back
  (`hal_dma_ch_release` for the port's own claim). The frame buffer no longer ends up
  using a channel it doesn't own.
- `dma_ch_abort`: stops a transfer, runs the same peripheral clean-up as a finished one
  (the rp2 port releases the SPI slave's CS after its FIFO has drained), sets the status
  back to idle. Deactivate uses it, so deactivating a busy channel works, and it clears
  an error status too.
- Setting a peripheral to what it already is no longer wipes its addresses.
- Frame buffer: one detach step (abort, clear its own flags and locks, unsubscribe,
  deactivate or release). A set-up that fails part way leaves the frame buffer with no
  DMA, so frames fall back to the blocking write. `frame_buf_dma_reinit` aborts a frame
  that doesn't finish within a second instead of giving up. The `auto_update_func`
  use after free is fixed.
- rp2: disabling a DMA interrupt also clears the channel's enable bit; an abort masks
  and acknowledges the channel's interrupt around it (needed on the RP2040).

Second round, same day: claims in one place, shared interrupt lines, aborted event.
Checked with the same hook plus a second channel (4, which shares interrupt line 0 with the
frame buffer's channel 0) doing RAM to RAM copies: 296 copies started, 296 completions, no
data errors, 11 release and re-claim cycles of the second channel, while the frame buffer
went through 9 rounds of reinit, abort, release and re-claim with no failures. The line
went off in the NVIC only when neither channel was on it.

- Claims: `board_claim_dma_ch` takes the framework's claim and tells the port
  (`hal_dma_ch_claim`); `board_claim_available_dma_ch` finds a free channel itself and
  skips any the port reports as taken outside the framework (`hal_dma_ch_is_available`);
  `board_release_dma_ch` is `dma_ch_release`. The rp2 port no longer claims on its own,
  and activating an unclaimed channel is an error.
- Interrupts: a line (`irq_t`) is shared. Each channel has its own enable
  (`hal_dma_ch_irq_set_enabled`), the line goes on with the first channel and off with the
  last, and the rp2 handler services every pending channel. Channels map to lines as
  `channel % NUM_DMA_IRQS`.
- `frame_buf` has a `write_aborted` event. Its aborted handler only cleans up: no
  `write_complete`, no restart of a pending or auto-update write.

Open:

- [ ] Not tested: a transfer that is really stuck (aborts were on healthy transfers),
      `auto_update_dma`, I2C as the destination, two channels completing in the same
      handler pass (not observed for certain), the RP2040.
- [ ] The interrupt line for a channel is fixed at `channel % NUM_DMA_IRQS`. Each line has
      its own priority and can be enabled on a different core, so this could become a
      per-channel setting.
- [ ] The drawing surface is not told when a frame is aborted: there is
      `drawing_surface_async_draw_completed` but nothing for "ended without being drawn".
      Anything waiting on that surface event waits for the next frame.
- [ ] The esp32 port still defines `hal_board_claim_available_dma_ch`, which nothing calls
      now. It needs `hal_dma_ch_claim` / `hal_dma_ch_is_available` when it is revived.
- [ ] `frame_buf_get_write_progress` reads 1.0 whenever a write is not marked in
      progress, which a caller can mistake for "finished".

---

## 14. Core: ring buffer, pools and the cli table (found 2026-12-12 with `lsblk`)

Fixed that day: `bin_read_into` in wrap mode called `memccpy` with the byte count as the
stop character, so a 1-byte read at the wrap point copied up to the whole buffer over the
caller's stack (the UART TX interrupt handler); and `container_prealloc_values` gave every
item of an expanded pool the same pointer, one past the end of the new block.
Fixed 2026-12-14: the table printing was rewritten, `lsblk` fills its rows correctly, and
the UART TX write waits for room, where it used to overwrite unsent bytes.

- [ ] The list of procs of a core was not sorted by priority (fixed 2026-12-18).
      It uses `prioritizable_compare`, which reads the priority from the first member of
      the item, and `proc_t` had `name` first: the list was ordered by the low bits of a
      name pointer. `sortlist_add` also called an item a duplicate when it *compared*
      equal to one in the list, so two procs with the same sort key could not both be
      added. With real priorities that would have been every second proc; with the name
      pointers it was a rare collision, which is how it was found (`run shout` failed,
      the three before it did not). Now `priority` is first in `proc_t`, a duplicate is
      the same value twice, and items that compare equal keep the order they were added
      in. `__task_compare` in the scheduler returns 1 for equal tasks to get around the
      old rule: that can go.
- [ ] `sortlist_t` keeps a count of its own next to the one of its base list.
      `sortlist_remove` and `sortlist_remove_at` did not update it, so the next
      `sortlist_add` failed its check ("count mismatch") although it had added the item.
      `sortlist_remove` also removed the first item that *compares* equal, which in a
      list sorted by priority is any item of that priority. Both fixed on 2026-12-18
      (found when the first process ever was removed from a core). Anything that
      removes through the base container leaves the count behind in the same way. The
      one such call, `container_remove_all(&STATE->tasks.base.base, ...)` in the
      scheduler, now sets the count again after it (not run: nothing uses tasks in the
      tsh build). The real fix is to drop the second count, or to give the sortlist its
      own remove-all. The wider question (2026-12-18): a list that is built on another
      one is not told when something acts on its base directly. Decide whether a base
      container should notify what is built on it, or whether the base should not be
      reachable from outside at all. Left alone unless it gets in the way again.
- [ ] `bin_read` (the slice version) in wrap mode sets `pos = rem` after wrapping; it
      should be `size - rem`. `ring_buffer_write` calls `bin_write` once before its own
      size checks and again after, so the data is written twice.
- [ ] The UART TX write path (`__uart_tx_queue`, rp2 `uart.c`) now waits for room when the
      ring buffer is full, and masks the UART interrupt on its own core while it uses the
      ring buffer. Two cores writing to the same UART at once are still not protected
      from each other. The RX ring buffer is still shared between the RX interrupt and
      the reader with no masking.
- [ ] `cli_table`: wrapping cuts at the column limit, not at word boundaries. Wide and
      combining characters are counted as one column. Nothing limits the table to the
      width of the terminal (`cli_writer_t.width`).
- [ ] `ansi_style_create_revert` (`cli.c`): the loop over `style->mode` starts at
      `sizeof(ANSI_GRAPHICS_BEGIN) - 1` (2) and not 0, so for the usual one or two
      character modes it never runs and the result is always `ESC[m` (reset everything).
      That works for a table cell, but it is not the mode-specific revert the code means
      to build, and it also resets colours set outside the cell.
- [ ] `slen_t` is `uint8_t`, so checks like `row >= 0` are always true and a negative
      index passed to a `slen_t` parameter wraps to a large one.
- [ ] `lsblk`: `PERM` prints the raw `bin()` text (`xx001011`), sizes are plain byte
      counts and `MOUNT` is a fixed `/`.
- [ ] `ansi_style_take()` and `__cli_init` both initialise `__ansi_style_pool`. If a log
      line takes a style before `__cli_init` runs, the pool is initialised twice.

## 15. Storage and file systems

How it works now is in [src/os/io/README.md](src/os/io/README.md#storage) and
[src/ports/rp2/README.md](src/ports/rp2/README.md#flash). State on 2026-12-17: the raw
erase/program path, `storage_partition_write_at` (read-modify-erase-write) and the rp2 flash
driver were rewritten and checked on the Pico 2 with core 1 running its scheduler:
`blktest --force` passes all 25 checks, its marker survives a reset and a reflash, and a
littlefs made with `format --fs lfs -p 1` mounts again after a reset and a reflash.
A file written with `echo "hello world" > /test.txt` reads back with `cat /test.txt` after
a reset, and `>>` and a second `>` behave as expected.
Directories (`mkdir`, `ls`, `cd`, `rm`, `rmdir`) were checked the same way, a file in a
nested directory reads back after a reset.
Not checked: a flash operation started on core 1, behaviour under load on core 1, and
files larger than a few lines.

### 15a. Next

- [ ] tsh file commands, see [src/modules/tsh/README.md](src/modules/tsh/README.md).
      Missing: `mv` and `cp` (`fs_move` takes the handle of an open file, `mv` needs a
      path version like `fs_remove_path`), `rm -r`, `touch`, more than one path per
      command (a positional arg takes one word), wildcards. `ls` does not sort.
- [ ] tsh sessions: there is one (`sh_local`), commands reach it with
      `tsh_session_of(cmd)`. Planned: one session per stream, a user and login per
      session, environment variables, mount points. The README has the rules that keep
      this possible. `fs_t.cwd` is unused since the working directory moved into the
      session: remove it.
- [ ] The fs api reports "exists", "not empty", "not a directory" and "is a directory"
      with borrowed codes (`CODE_DUPLICATE`, `CODE_INVALID_OPERATION`,
      `CODE_INVALID_TYPE`, `CODE_INVALID_TARGET`). Give them codes of their own.
- [ ] tsh keeps one `fs_t` per storage device (`file_systems[]`) and
      `fs_cmd_parse_lfs_config` initialises it again on every `mount` and `format`,
      which allocates a new `lfs_t` and a new handle table each time and forgets a
      mount that was there. Paths have no mount point: `echo`/`cat` use the first
      mounted file system (`fs_cmd_get_mounted`).
- [ ] tsh has no redirection or pipes. `>` and `>>` are arguments of `echo`.
- [ ] cli, see [docs/cli-commands.md](docs/cli-commands.md): `valid_values` of an arg
      are shown in the help but not enforced. Only `cli_cmd_get_str_req` falls back to
      an arg's `default_value`. A positional arg takes one word, so `echo one two`
      needs quotes. `ls.c` and any
      new command should report through `cli_cmd_println` / `cli_cmd_fail`.
- [ ] cli terminal (echo, prompt and line editing are in, see "The terminal" in
      [docs/cli-commands.md](docs/cli-commands.md)). Missing: history, cursor movement
      inside the line (arrow keys are skipped), tab completion, a way for Ctrl-C to stop
      a running command.
- [ ] The cli writes LF and relies on the stream to send CR LF (`translate_crlf` of the
      UART, set by tsh). For a cli on any other stream this output translation should
      be an option of the cli writer or of the stream api.
- [ ] The stream printf (`npf_begin_stream`) used the size and write position of a
      stream as the end of the text. For a UART that is its 256-byte tx ring buffer, so
      lines to the cli and to the log were cut short whenever the ring's write position
      was near its end. Fixed on 2026-12-17 for UART, SPI, I2C and OTHER streams (no
      end). `STREAM_TYPE_UNKNOWN` streams keep the old limit: check whether any of them
      is really a device.
- [ ] The boot automount (`__initialize_fs`) logs nothing on the serial port, not even
      for the partitions it can't mount. Not looked into: it may run before the log or
      the storage devices are up. `lsblk` shows `/` as the mount point of everything.
- [ ] `hal_cpu_core_run` with `await_ready_timeout > 0` enables `CORE0_SIO_IRQ` with
      `__core0_sio_irq_handler`. The SIO fifo line now belongs to the SDK's lockout
      handler on both cores, and `irq_set_exclusive_handler` asserts when a different
      handler is already installed. Nothing passes a timeout today (`cpu_core_run`
      passes 0). The ready/exit signals over the fifo (`__multicore_signal_send`) are
      popped and dropped by the lockout handler on the receiving core. Move them to
      doorbells, or to one fifo handler that serves both. `__core0_sio_irq_handler` and
      `__core1_sio_irq_handler` are unused now.
- [ ] Power-loss safety for `storage_partition_write_at`. Between its erase and its
      program the old content of the erase unit exists only in ram. Wanted for a future
      system/BIOS partition that lives outside a file system. Sketch: a journal in the
      `FSWAP` partition: write the new content of the unit plus a header (target offset,
      length, sequence number, CRC) to swap, mark it valid, erase and program the
      target, mark it done. At boot a valid, not-done entry is replayed. The swap sectors
      take one erase per write, so rotate through the 16 sectors of the partition. The
      alternative for small records is an A/B pair of sectors with a sequence number and
      a CRC, which needs no swap. `FSWAP` has no read or write permission today (masks
      `0b110` / `0b010` in `flash.c`) and nothing uses it.
- [ ] fstab is switched off (`CFG_IO_FS_FSTAB` defaults to false in
      `config/t3/config.in.yaml`). The code is still in `fs.c` and has these problems: it
      puts the table at offset 0 of the first read/write partition, which is where
      littlefs keeps its superblock. `__fstab_load` reads from offset 0 (the key) and not
      from after it, reads the fields only when the version is older than current, and
      reads the entries into the `entries` pointer itself. `__fstab_save` never writes the
      entries. The erase of `sizeof(FSTAB_KEY)` bytes is refused (not a whole sector). No
      CRC. Options when it comes back: no table at all (boot probes each partition, as the
      automount does now), a file in the root file system, or a small partition with A/B
      copies.

### 15b. rp2 flash driver (`src/ports/rp2/src/flash.c`)

- [ ] Interrupts are off for the whole of an erase (about 50 ms per sector, more for
      several sectors in one call). Nothing splits a long erase into sectors with the
      interrupts back on in between.
- [ ] `FLASH_PERSISTENT_START`/`FLASH_PERSISTENT_END` describe the last bytes of flash,
      but the partition order is ROM, STOR, FSWAP. They are unused.
- [ ] The partition table is a set of macros in the driver. Sizes should come from the
      board config.
- [ ] The `current_op` bookkeeping (`__begin_op`/`__end_op`) is not atomic and does not
      protect against two cores. The SDK's lockout mutex does that when the lockout path
      is used.

### 15c. `storage.c`

- [ ] `storage_partition_write_pattern_at` and `storage_partition_set` call
      `storage_partition_write_at` once per pattern, so on flash a fill is one
      read-modify-write of a sector per pattern. Build the data a sector at a time.
- [ ] `storage_partition_stream_init` does not set `device` on the stream
      (`__storage_stream_seek` needs it). The stream code is untested. On flash a stream
      write goes through `storage_partition_write_at`, so small writes are slow.
- [ ] `__storage_partition_validate`: for partition 0 every branch of the alignment
      check ends in an error. The fix-up for an unaligned start adds the remainder and
      should add `block - remainder`, and it does not move `bounds.end`.
      `storage_device_init` keeps only the result of the last partition.
- [ ] `storage_partition_get_addr` returns an address with `partition` not set, and
      `storage_partition_get_abs_addr`/`get_rel_addr` use the device base and not the
      partition start.
- [ ] `storage_bounds_validate` compares an absolute `end` with the device size, and
      looks up the partition of `end`, which is now one past the range.
- [ ] `storage_ptr_t` is `void *` and holds both real pointers and offsets. An offset
      type (`uint32_t`) for device and partition offsets would remove most of the casts
      and the absolute/relative guessing in `storage_partition_find_addr`.
- [ ] The block size littlefs uses comes from `primary_segment_unit`, the erase calls
      check against `min_erase_unit`. They are the same on rp2 (one sector). Use one.

### 15d. `fs.c`

- [ ] `lfs_config_init` sets `context` to the `fs_config_t`, the callbacks cast it to
      `fs_t`. `__lfs_try_mount` mounts in that state. It only works because both structs
      start with `partition`.
- [ ] `__lfs_try_mount` leaks on the `lfs_config_init` failure path and never sets
      `part->fs`. The automount tries it on every partition, including the firmware
      (`ROM`) and `FSWAP` (no read permission, logs an error at every boot).
- [ ] `fs_stat` assigns the result to its own parameter and returns nothing useful.
      `fs_get_hnd` is a stub.
- [ ] `__lfs_sync` does nothing, which is right while nothing below littlefs caches.

---

## 16. Runtime modules and processes

The plan and the reasons are in [docs/runtime-modules.md](docs/runtime-modules.md):
modules as executables on storage, started from tsh or from code, running as processes
with exit codes and standard streams. Nothing is built yet. In the order to do it:

The survey of processes and the scheduler is done (2026-12-18) and is in the plan,
"Survey: processes and the scheduler today". v1 needs no context switch.

- [x] Module handlers get the module as an argument (`update(module_t *self)`), done
      2026-12-18 for `module_t`, `tsh`, `tests/display_test`, `tests/spi_loopback`,
      `tests/cli_table_test` and the module template. tsh keeps its state in its
      instance (`self->impl`).
- [ ] State of the kept modules after the handler change (2026-12-18, each built from
      a clean `build/` and flashed to the Pico 2): `tsh` works; `cli_table_test` passes
      its 93 checks; `spi_loopback` builds, starts and sends, and every message fails
      with "received 0 of N bytes", which is what missing jumper wires look like
      (GPIO8/9 carry the tsh UART on the bench now): run it again with the wiring of
      its README before trusting SPI; `display_test` builds and was seen drawing to the
      display from its update loop with the debugger, but logged nothing on UART0 and
      nobody looked at a display. `spi_loopback` also had a stale call,
      `spi_master_init` with the device argument it no longer takes: fixed.
- [ ] The other tests (§6) still have handlers without `self` and will not compile
      until they are updated or removed. The three test modules above take `self` but
      still keep their state in global variables: move it into the instance when a
      module has to run more than once.
- [ ] tsh still has one global session (`sh_local`), reached by `tsh_session_of` as a
      fallback and by `fs_cmd_parse_lfs_config` directly.
- [x] The module registry stays after startup, with lookup by name (`module_find`) and
      entries that are only started on request (`manual_start`). Done 2026-12-18.
- [x] End of a process: `module_exit` / `proc_request_exit` with an exit code, the
      `on_exit` event, and a failed update that ends the process under the scheduler.
      Done 2026-12-18.
- [x] Start a compiled-in module by name from tsh, as a process with an exit code:
      `run`, `kill`, `lsmod`, tried with the demo modules `hello`, `crash` and `idle` in
      `src/modules/tsh/progs/demo.c`. Done 2026-12-18.
- [ ] One state machine for a running module: `module_state_t` and `proc_status_t` are
      still two. `lsmod` shows the one of the module.
- [ ] A failed update now ends a module. `display_test` and `spi_loopback` were built
      and flashed with that change and were not ended in 20 s, but `display_test` logged
      nothing in that time, so that is not proven for it. If a test module turns out to
      return a failure from `update` in normal operation, give it an error handler or
      fix the return.
- [x] Standard streams of a process, a pipe stream, end of stream, `run` in the
      foreground and with `&` in the background, Ctrl-C. Done 2026-12-18, see "What is
      built" in the plan.
- [x] Arguments for a module, modules started by their name, and pipes between them.
      Done and run on the board 2026-12-18, see "What is built" in the plan.
- [x] Memory accounted to the running process, `proc_alloc` freed on exit, `free` and
      the MEM column of `lsmod`. Done 2026-12-18.
- [ ] `TRACK_ALLOCS` is 1 now (a `#define` in `src/common/inc/t3/mem.h`): make it a
      config option. With it on, tsh and `cli_table_test` run clean; `spi_loopback`
      builds; `display_test` builds and runs (268 allocations, 230 KB after start), not
      looked at on a display. What it costs: 24 bytes of header and one entry in a hash
      table for every allocation, and a table lookup on every free.
- [ ] The table of allocations is one hash table for both cores, with no lock that is
      known to work (see §12). Two cores allocating at the same time can corrupt it.
      Not seen so far, core 1 does little. Needed before core 1 runs real work.
- [ ] Resources of a process: open files, claims, event subscriptions and timed
      functions are not released when a process ends. Keep a list of them on the proc,
      each with a way to release it, and release them in `proc_exit` before the memory.
- [ ] What is "left behind" by a process is only reported. Go through the framework
      calls that allocate for good while a process runs (a pool that grows, a table
      that grows) and decide for each: account it to the system, or tie it to a
      resource of the process.
- [ ] `__init_mem` returned early when `build_os.sh` had not written the two size
      constants into `mem.c`, and left memory "initializing" for good, so `alloc_os`
      was never usable in a plain cmake build. It carries on now. The constants are
      still 0 in such a build: `mem_available`, and telling where a pointer lives, are
      wrong then (§1, generated files).
- [ ] After that: arguments declared like command arguments, so that a module has
      help and its arguments are checked. Today a module gets the raw words.
- [ ] A command of the shell can only be the first part of a pipe, and its output has to
      fit in the pipe, because commands run to their end in one go. Commands that write
      a lot (`help`, a long `ls`) lose the rest, with a message. Goes away when commands
      can be programs too.
- [ ] `|`, `&`, `>` and `>>` only count as such with a space on each side: the line is
      split at spaces and nothing else. Part of turning tsh into an interpreter.
- [ ] **Stream `write` should return a `vlen_t`** (bytes written, or a negative code),
      like the read functions do since they were changed. Today `write` and the
      `stream_write*` helpers return a `code_t`, so a stream can't say "wrote 5 of 12".
      The pipe works around it with all-or-nothing writes. Touches every stream
      implementation (uart, spi, i2c, storage, bin, tcp, the capture stream of
      `cli_table_test`) and the callers that pass the result on as a code. Do it as a
      change of its own.
- [ ] `module_t.get_comm_streams` is from the `sys/comm` work and has nothing to do with
      the standard streams of a process (`proc_t.in/out/err`). It is stale: rename or
      redesign it with `sys/comm` after v1. Left alone for now to keep changes small.
- [ ] `bin_stream` ([bin.c](src/os/core/bin.c)) is a block of data with a position, not a
      queue: reading does not consume, there is no empty or full. It stays what text,
      json and http use. `bin_stream_init_from_rbuf` only plugs the reader and writer of
      a ring buffer into those same functions and bypasses the ring buffer's own
      read and write, so it does not behave as a ring (`can_read` stays true once
      something was written). Nothing calls it: remove it, or rebuild it on
      `pipe_stream`. Consider renaming `bin_stream` to `mem_stream`.
- [ ] The pipe is not safe between cores or from an interrupt. Processes on different
      cores can't be connected yet.
- [ ] In the foreground the terminal is passed on byte by byte, with echo, without line
      editing (no backspace). What is typed while a program runs goes to the program,
      not to the next command line.
- [ ] `stream_init` with a NULL config read `cfg->owner` through the NULL pointer (fixed
      2026-12-18). It also sets `self->write = stream_write`, and `stream_write` calls
      `stream->write`: a stream that sets neither `write` nor `write_byte` recurses
      until the stack is gone.
- [ ] `module_launch` has to be called on the core the module runs on. A module that
      asks for another core can't be launched from tsh yet.
- [ ] A module has one static instance and one proc. A second run of the same module at
      the same time needs instances made at run time.
- [ ] Remove the demo modules once real programs exist.
- [ ] Smaller finds of the survey: `proc_stop_wait` can't work on the core the process
      runs on; `__module_proc_init` calls `module_update`; `yield()` and `proc_sleep`
      do not give the cpu to another process; `port_switch_context` clears the PendSV
      pending bit where it should set it (§4).
- [ ] Standard streams per process, pipes as ring-buffer streams, end of stream and
      back-pressure in the stream api. Then `|`, `&&`, `$?`, foreground and background
      in tsh, Ctrl-C stops the foreground process.
- [ ] Cleanup on exit: a heap region per process, tracking of open files, claims and
      subscriptions.
- [ ] A way to get files onto the device (transfer over the terminal, or a host tool
      that builds a littlefs image).
- [ ] The function table: what is in it, versioning, opaque handles in place of
      config-dependent structs.
- [ ] The binary format and the host tool that builds it from an ELF. The loader: load
      into RAM, relocate, run the startup hooks, start. PATH lookup in tsh.
- [ ] Hosted port: tyos as a linux program for testing without hardware (main loop, log,
      cli, time, memory, storage on a file). Depends on §2 and §3.
- [ ] Later: run from storage, blocking programs, linking by name, memory protection,
      signing, a bytecode VM.
- [ ] Built on top, see "Built on top of this" in the plan: modules placed into a file
      system image at build time, upload and install at run time; a supervisor that
      starts and stops modules on triggers (device states); module arguments declared
      like command arguments; tsh as an interpreter with scripts and a boot script;
      links between devices (framing and channels over a stream, remote tsh, messages
      on `sys/comm`, CAN as one transport).
