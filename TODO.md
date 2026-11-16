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

- [ ] **Stop reporting failed builds as successful.** `tools/sh/build.sh` and
      `build_os.sh` save cmake's output in `$(...)` and never check its exit code.
      `parse_build_output`, used by `build_os.sh`, only looks at memory usage, so a
      compile error prints "succeeded". Stream the output (tee it to a log file) and stop
      on a non-zero exit.
- [ ] **Stop rewriting `src/os/core/mem.c` and building twice.** In `build_os.sh`,
      `parse_build_output` writes the static RAM/flash sizes into a tracked source file
      and forces a rebuild. Read linker symbols at runtime instead (`__bss_end__`,
      `__end__`, `__HeapLimit`, `__flash_binary_end` in the pico-sdk linker scripts).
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

- [ ] Archive or delete obsolete modules. Bring the rest onto the `tyos_mod_create`
      template layout (see `tests/spi_loopback`).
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
