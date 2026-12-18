# tyos

**tyos** is a C framework for microcontroller applications. It provides a common library
(containers, memory, logging, time, events, streams, math, GUI and more) and a hardware
abstraction layer (HAL), so the same application code can run on different
microcontroller families.

By default the framework also runs as a **minimal operating system**. It provides the
entry point, initializes and configures itself, then loads user code packaged as
**modules**. Switching a build from one app, test or service to another is a matter of
choosing a different module.

Throughout the code the framework uses the `t3` prefix (`t3_`, `t3/…` headers, `T3_*`
variables).

> **Status:** early and actively evolving. **rp2** (RP2040 / RP2350) is the main port and
> the one kept working. esp32, stm32 and avr have built and run in the past but are
> currently dormant. The build system is being reworked. See [TODO.md](TODO.md) for known
> issues and planned work.

---

## Goals

- **Write once, run on many MCUs.** Application code talks to the framework and the HAL,
  not to a vendor SDK.
- **Use only what you need.** Each subsystem is switched on with a *cap* (capability
  flag), so a build includes only what its modules use. Eventually caps will be worked
  out automatically from what a module declares.
- **Start new work quickly.** A new app, test or experiment is a new module with a small
  yaml manifest and some C code.
- **Declarative configuration.** A module's yaml describes its components, IO
  requirements, config and resources, and its C code implements the behavior. Think
  ESPHome, at a lower level.
- **Tools that work outside the IDE.** Everything the editor integration does is also
  available from the command line.

---

## Repository layout

| Path | What it is |
| --- | --- |
| `src/common/` | The root of the framework: shared types, macros, ids and generated config. Everything may depend on it; it depends on nothing in the framework. |
| `src/os/` | The framework itself, split into namespaces (see below). |
| `src/os/hal/` | HAL function signatures. Each port implements them. |
| `src/ports/` | Hardware-specific code: HAL implementations, board definitions, SDKs and toolchain setup for each MCU family. |
| `src/lib/` | Third-party libraries, kept as separate from the framework as possible. |
| `src/modules/` | Modules (apps, services, tests and examples) that run on the framework. |
| `config/` | Framework-wide config definitions (`config/t3/config.in.yaml`), caps definitions and env config. |
| `tools/py/` | Python build tooling (`tyos` package): config merging, code generation, caps, resources, module scaffolding. |
| `tools/cmake/` | CMake helper library used by the build. |
| `tools/sh/` | Shell entry points for build, flash and monitor. |
| `data/` | Templates, generated ids and other build data. |
| `test/` | Framework tests. |
| `docs/` | Documentation and reference material. |

---

## Framework layers

The namespaces under `src/os` form a **one-way dependency graph**. Code may include and
call into lower layers, never higher ones.

```text
 modules           apps, services, tests                  (src/modules, or external)
 ───────────────────────────────────────────────────────────────────────────────────
 sys               kernel, scheduler, processes, module loader
 gui / ic / audio / net
                   GUI and drawing, drivers for external chips (displays, shift
                   registers…), audio, networking
 io                on-chip peripherals: gpio, spi, i2c, uart, dma, irq, adc, pwm…
 core              memory, logging, time, events, streams, atomics, math, json, cli…
 hal               function signatures that each port implements
 common            shared types, macros and config
 ───────────────────────────────────────────────────────────────────────────────────
 ports             rp2, esp32, stm32, … (implement hal on top of each vendor SDK)
```

This rule isn't fully enforced yet. Some includes still point the wrong way, which is why
the default build compiles everything into a single binary. Don't add new ones. See
[TODO.md](TODO.md) §2.

---

## Ports

A **port** is a microcontroller family: whatever owns the toolchain, startup code, linker
script and vendor SDK. Inside a port:

- **Chip variants** live in subdirectories (e.g. `rp2/src/rp2040`, `rp2/src/rp2350`).
- **Boards** are yaml files with inheritance (e.g. `rp2xxx.yaml` → `t3_board_rp2350.yaml`
  → `t3_board_pico2.yaml`). A board declares hardware caps, board specs (memory map,
  peripheral counts, pins) and its CPU.
- **CPU architecture** support (Cortex-M, RISC-V) is planned as a separate shared layer.
  A board would select it through its `cpu:` key, so code like context switching and
  fault handling is written once per architecture instead of once per vendor.

| Port | Chips / boards | State |
| --- | --- | --- |
| `rp2` | RP2040, RP2350: Pico, Pico W, Pico 2 | Active, most complete HAL |
| `esp32` | ESP32 family (ESP-IDF) | Dormant |
| `stm32` | STM32F1, STM32F7 | Dormant |
| `avr8` | AVR | Dormant |
| `arm` | Cortex-M CPU descriptions | Stub for the planned architecture layer |

---

## Configuration

A build is configured through four mechanisms:

- **Caps** are feature switches. *HAL caps* describe what the hardware has and come from
  the board yaml (`DMA`, `PIO`, `MULTICORE`…). *OS caps* select which framework features
  are compiled in (`CORE_LOG`, `IO_SPI`, `IC_DISPLAYS`…). Code is guarded with
  `#if OS_CAPS(CORE_LOG)` or `#if HAL_CAPS(DMA)`.
- **Config values** are declared with a type, default and description in
  `config/t3/config.in.yaml`. Ports, boards and modules can override them. They reach C
  as `CFG_*` defines, named after their path in the yaml, e.g. `cfg.core.log.DEF_LOG_SEVERITY` becomes
  `CFG_CORE_LOG_DEF_LOG_SEVERITY`.
- **Board specs** are constants from the board yaml (`BOARD_RAM_SIZE`, `BOARD_SPI_COUNT`…).
- **Resources** (`resx`), such as fonts, are only compiled in if a module asks for them.

The tooling merges all of these into a generated config header that `t3_common.h`
includes.

---

## Modules

A module is a self-contained piece of user code: an app, service, test or example. It
provides:

- **A manifest, `t3_mod.yaml`:** name, config overrides, required caps and resources.
  This is the module's single source of truth.
- **A `module_t`** with lifecycle callbacks (`load`, `init`, `start`, `update`, `stop`,
  `enable`, `dispose`) and optional typed hardware requirements (e.g. "one GPIO for the
  LED"), so the module doesn't hard-code pins. Every callback gets the module as its
  first argument (`code_t update(module_t *self)`), and the module keeps its state in
  the struct behind `self->impl`, not in global variables.
- **The code that implements the behavior.**

```yaml
t3:
    name: display_test
    type: mod
    cfg:
        io:
            spi:
                ATOMIC_OPS: true
    reqs:
        os:
            - IO_SPI
            - IC_DISPLAYS_ST7789v2
            - GUI_FONTS
    resx:
        - FONT_FAMILY_ROBOTO_REGULAR
```

Modules register themselves at startup. The kernel then loads, initializes and starts
each one. Modules don't have to live in this repo: an app can be its own project
alongside `tyos` and be included in the build.

Create a new module from the template with:

```sh
tyos_mod_create <name> --root_dir src/modules/tests
```

The long-term direction is for `t3_mod.yaml` to describe a module's components and IO the
way ESPHome does, with caps worked out automatically from them.

---

## Build system

### How it's designed to work

```text
  tyos CLI (Python)                     ← the single entry point; also used by the IDE
    │ resolve: board → port → modules → caps → merged config
    │ generate: config header and a build description, written into the build dir
    ▼
  port entry point (CMake)              ← each port sets up its SDK the SDK's way
    │ rp2: pico_sdk_init()   esp32: ESP-IDF   stm32: CMSIS + toolchain
    ▼
  framework libraries (CMake)           ← t3::common, t3::core, t3::io, … + modules
    ▼
  firmware image in build/<board>-<project>/
```

- **Python** handles everything that needs logic: reading yaml, merging config, resolving
  caps, checking a module against a board, and generating code. All of it happens before
  CMake runs.
- **CMake** only describes targets: sources, include paths, defines, linking and
  toolchain.
- **Shell scripts** are thin wrappers, so the tooling also works on Windows.
- **One build directory per target.** All generated files live there, so switching
  boards or modules never needs a clean, and builds for different targets can sit side
  by side.
- **The framework is a library, not the entry point.** Each port's SDK keeps control of
  its own build, and the framework is linked in.

### Building today (Linux, rp2)

The build is partway through the move to that design. Today it is driven by shell
scripts and environment variables:

1. **Get the sources and submodules.** You need at least `src/ports/rp2/sdk`,
   `tools/py/ty3` and the libraries your modules use.
2. **Install the toolchain and environment:** `tools/sh/setup_env.sh` installs the ARM
   toolchain, CMake and OpenOCD dependencies (apt) and adds `TYOS_DIR` and related
   variables to `~/.bashrc`. Check the paths in it first.
3. **Install the Python tooling** into `.venv` at the repo root:

   ```sh
   python3 -m venv .venv && . .venv/bin/activate
   pip install ./tools/py/ty3
   pip install -e ./tools/py
   ```

4. **Choose a target and modules** in `tyos.env`: `HAL_BOARD`, `PICO_BOARD` and
   `INCLUDE_MODULES`.
5. **Build:** `tools/sh/build.sh` produces `build/src/tyos.elf`.
6. **Flash and monitor:** `tools/sh/flash.sh` (OpenOCD over SWD with a CMSIS-DAP probe)
   and `tools/sh/monitor.sh` (serial, `COMM_PORT`).

Known rough edges until the rework lands:

- After changing `tyos.env`, delete `build/` so CMake reconfigures.
- Check the build output yourself, because a failed compile may still be reported as
  success.
- `tools/sh/build_os.sh` may rebuild once and modify `src/os/core/mem.c`.

All three are tracked in [TODO.md](TODO.md) §1.

---

## Guidelines

- **Dependencies point one way.** Don't include a higher layer from a lower one, and
  don't add function declarations to `src/common` that are implemented elsewhere.
- **Third-party code stays untouched.** Upstream libraries live in `src/lib/<name>/` as
  submodules, with framework glue and config beside them. Change a library through its
  own config hooks first, small patch files second, and a fork only as a last resort.
- **Ports keep vendor code out of the framework.** Anything that includes an SDK header
  belongs in `src/ports`.
- **Everything the IDE does also works from the command line.** The VSCode extension
  calls the same tools.
- **Generated files belong in the build directory**, not in the source tree. That's the
  goal; see TODO.md for what still needs to move.

---

## Further documentation

The [docs index](docs/README.md) explains where documentation lives and tracks which
guides exist. Available now:

- [Build system internals](docs/build-system.md): how today's build works, and how to
  debug it

Planned (see [TODO.md](TODO.md) §8): architecture and layering rules, a port guide, a
module guide and `t3_mod.yaml` reference, a config and caps reference, and getting
started for each port.
