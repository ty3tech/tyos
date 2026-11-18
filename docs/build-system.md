# Build system internals (current)

This describes how the build **actually works today**, for anyone tracing or debugging it.
The planned design is in the [README](../README.md#build-system), and known problems are
in [TODO.md](../TODO.md) §1. Update this page when the build changes. Written 2026-11-16
from a read-through of the rp2 path.

The build crosses between three languages: **bash** (`tools/sh`), **CMake** (`tools/cmake`
and the `CMakeLists.txt` files) and **Python** (`tools/py/tyos`, installed as console
scripts). They pass information through environment variables, generated files and
printed output.

---

## 1. Entry points

| Entry | Used by | What it does |
| --- | --- | --- |
| `tools/sh/build.sh [t3\|port]` | VSCode task "Build TYOS" | Configures once (only if `build/CMakeCache.txt` is missing) with `--preset=$TYOS_PRESET`, builds target `tyos`, then runs the port build script. |
| `tools/sh/build_os.sh` | nothing in the repo | Configures without a preset, builds, runs `parse_build_output`, and rebuilds if memory usage changed (see §6). |
| `tools/sh/build_port.sh` | — | Runs only the port build script. |
| `tools/sh/flash.sh`, `monitor.sh`, `run.sh` | VSCode tasks | Run the port's `<port>_flash.sh` / `<port>_monitor.sh`. |
| `t3.sh <cmd>` | manual | Runs `tools/sh/<cmd>.sh`, or `src/ports/<port>/tools/<cmd>.sh`. |

Every script sources `tools/sh/__init__.sh`, which:

- needs `TYOS_DIR` (and falls back to `~/src/t3/tyos`), and sources `~/.bashrc`;
- sets `TYOS_PRESET` to the hostname if it isn't set already, and chooses an OpenOCD
  interface for that preset;
- loads `tyos.env` into the environment.

Port scripts live in `src/ports/<port>/tools/<port>_<cmd>.sh` and are loaded with
`import_port_script <cmd>`.

---

## 2. Inputs

| Input | Purpose |
| --- | --- |
| `tyos.env` | Main target selection: `HAL_BOARD`, `PICO_BOARD`, `INCLUDE_MODULES`, `LOG_LEVEL`, `CMAKE_BUILD_TYPE`… Read by **both** bash (`load_env`) and CMake (`load_env_files`). |
| `<module>/*.env` | Extra env files from each included module, also loaded by CMake. |
| `CMakePresets.json` | Presets: `default`, port presets (`rp2`, `esp32`, `stm32`) and machine presets named after hostnames. |
| `config/t3/config.in.yaml` | Declares every config value (type, default, description). |
| `config/caps.in.yaml` | The list of all known caps. |
| `src/ports/<port>/t3_port.yaml` | Port specs and config overrides. |
| `src/ports/<port>/boards/*.yaml` | Board specs, hardware caps and CPU, with inheritance. |
| `src/ports/<port>/caps/*.cmake` | The port's HAL caps, included by CMake. |
| `<module>/t3_mod.yaml` | Module config, reqs and resx. Read by Python. |
| `<module>/caps.cmake`, `resx.cmake` | Module caps and resources, read by CMake. A module **must** have `caps.cmake`. |
| `config/env/` | `T3_ENV_PATH`: adds `env.c`/`env.h`/`env.cmake` to the build. |

**Variable precedence:** `t3_find_var(X)` (`tools/cmake/utils.cmake`) uses `$ENV{X}`
first and the CMake variable or cache value second. **An environment variable overrides
`-D` on the command line.**

**Reconfiguring:** CMake doesn't track `tyos.env` as an input, and `build.sh` only
configures when the cache is missing. After editing `tyos.env`, delete `build/`.

---

## 3. Configure flow (rp2)

`cmake --preset=<host> -S . -B build` runs the root `CMakeLists.txt`:

1. **`tools/cmake/t3.cmake`** sets the path variables (`T3_*`, `TYOS_DIR`) and the library
   scope settings. `t3_configure_as_exe()` is the default.
2. **`env.cmake`** loads `*.env` from the repo root into the environment. Then
   `INCLUDE_MODULES` becomes a list of absolute module paths, and each module's `*.env`
   is loaded.
3. The rest of the CMake library is included (`caps`, `resx`, `target`, `configure`,
   `execute`, `modules`) and then **`init.cmake`**, which:
   - requires `HAL_BOARD`; `HAL_TARGET` defaults to its **first 3 characters**
     (`rp2pico2` → `rp2`);
   - maps `HAL_TARGET` to `T3_PORT_NAME` and includes
     `src/ports/<port>/<port>_init.cmake`. For rp2 this includes `pico_sdk_init.cmake`
     **and calls `pico_sdk_init()`**, before `project()` runs. The pico-sdk docs call
     `pico_sdk_init()` after `project()`; worth checking;
   - calls `port_parse_part_num(HAL_BOARD)`, which the port defines.
4. `port_invoke(pre_config_project)` → `project(tyos C CXX ASM)` →
   `port_invoke(post_config_project)`.
5. **`py_cmd(pre_config --port=…)`** goes CMake → `tools/sh/py_cmd.sh` (sources
   `__init__.sh` and `~/.bashrc`) → Python `pre_config`. It reads `config.in.yaml` and
   writes the generated config and manifest CMake files (§5).
6. Includes `tools/cmake/__generated/config_defaults.generated.cmake`, adds `config/env`,
   then **`src/CMakeLists.txt`**:
   1. Defines `DEBUG`, `SYSENV`, `HAL_BOARD`.
   2. **HAL caps:** `port_invoke(include_hal_caps)`, falling back to
      `src/ports/<target>/caps/<board>.cmake` or `<target>.cmake`.
   3. **OS caps:** `reqs.generated.cmake`, then each module's `caps.cmake` and
      `resx.cmake`.
   4. Adds subdirectories `common`, `lib`, each module (into `build/modules/<name>`)
      and `os`.
   5. `port_invoke(init_toolchain)`; creates the executable (`pre_config_exe` →
      `add_os_executable` from the port or the `t3_` fallback → `post_config_exe`);
      adds `ports` (`pre_hal_lib` / `post_hal_lib`).
   6. Defines `REGISTERED_MODULES_COUNT`, applies global compile and link flags, and
      runs `t3_configure_all()`.
   7. Writes `build/tyos.{src,inc,specs,caps,resx,defs}`. These are useful for
      debugging (note `.resx` currently contains the caps list, a known bug).
   8. **`py_cli(post_config …)`** generates `src/common/inc/t3_config_generated.h` from
      the modules, port, board, caps, resx and specs.
   9. **`py_cmd(pre_build)`** copies headers and runs the port's Python command.
   10. `port_or_t3_invoke(build_exe)`, then **`py_cmd(post_build)`** and
       `port_invoke(post_build)`. Despite the name, the Python `post_build` runs here,
       at configure time. It resets the two constants in `src/os/core/mem.c` to 0 (§5).

## 4. Build step

`cmake --build build --target tyos` → `build/src/tyos.elf`. The linker prints memory
usage (`-Wl,--print-memory-usage`), and the rp2 port writes `size.txt` after the build.
`build.sh` then runs `rp2_build.sh`, which calls `rp2_pio_compile -f` to regenerate the
`*.pio.h` files. That happens **after** the compile, so an edited `.pio` file needs a
second build.

---

## 5. Generated files

| File | Written by | Read by |
| --- | --- | --- |
| `tools/cmake/__generated/config_defaults.generated.cmake`, `config.generated.cmake` | Python `pre_config` | root `CMakeLists.txt` |
| `tools/cmake/__generated/manifest.generated.cmake`, `reqs.generated.cmake` | Python `pre_config` (`gen_build_manifest`) | `src/CMakeLists.txt` |
| `tools/cmake/__generated/caps.out.cmake`, `config/caps.out.yaml` | `tyos_gen_caps` | caps resolution |
| `tools/cmake/__generated/resx.out.cmake` | `tyos_gen_resx` | resource includes |
| `src/common/inc/t3_config_generated.h` | Python `post_config` (template: `data/templates/t3_config_generated.h`) | `t3_config.h` → everything |
| `build/tyos.{src,inc,specs,caps,resx,defs}`, `build/compile_commands.json` | CMake | you, when debugging |
| `src/os/core/mem.c` (two constants) | Python `post_build` on every configure (sets both to 0), and `parse_build_output` in `build_os.sh` (sets the real sizes). A copy goes to `data/__bak/__mem.c.bak`. | runtime memory stats |
| `src/ports/rp2/src/**/*.pio.h` | `rp2_pio_compile` | rp2 sources |

All generated files except those under `build/` are written into the source tree and
gitignored, so only one target's generated files exist at a time. The top-level `cmake/`
directory, including its `__generated/` folder, is a leftover that nothing references.

---

## 6. Python commands

Installed by `pip install -e tools/py` (see `tools/py/setup.py`):

| Command | Role |
| --- | --- |
| `pre_config`, `post_config`, `pre_build`, `post_build` | Build stages called from CMake. All four run during configure, including `post_build` (`src/CMakeLists.txt`), which calls `update_mem_usage()` with no sizes and so zeroes the constants in `mem.c`. |
| `parse_build_output` | Reads the linker's memory report and rewrites `mem.c` with the real sizes. Only `build_os.sh` uses it. |
| `tyos_gen_config`, `tyos_gen_caps`, `tyos_gen_resx`, `tyos_gen_id`, `tyos_gen_fonts` | Generators that can be run on their own. |
| `tyos_mod_create`, `tyos_mod_create_test`, `tyos_mod_create_sys` | Scaffold a module from `data/templates`. |
| `rp2_pio_compile`, `rp2_parse_board_code`, `esp32_*`, `flash_esp32` | Port helpers. |

---

## 7. Port hooks

`port_invoke(name)` calls `${HAL_TARGET}_name` **if it exists**, using a name built from
a string, so IDE "go to definition" can't follow it. `port_or_t3_invoke(name)` falls back
to `t3_name` and fails if neither exists.

| Hook | Called from | rp2 | esp32 | stm32 |
| --- | --- | --- | --- | --- |
| `pre_config_project` / `post_config_project` | root `CMakeLists.txt` | post ✓ | | |
| `include_hal_caps` | `src/CMakeLists.txt` | | ✓ | ✓ |
| `init_toolchain` | `src/CMakeLists.txt` | | ✓ | |
| `pre_config_exe` / `post_config_exe` | `src/CMakeLists.txt` | post ✓ | pre ✓ | |
| `add_os_executable` (+ `t3_` fallback) | `src/CMakeLists.txt` | | ✓ | |
| `build_exe` (+ `t3_` fallback) | `src/CMakeLists.txt` | ✓ | | |
| `post_build` | `src/CMakeLists.txt` | | | |
| `pre_hal_lib` / `post_hal_lib` | `src/ports/CMakeLists.txt` | | | |
| `target_sources` | `tools/cmake/target.cmake` | | | |

Each port also defines the plain-named functions `port_parse_part_num` and
`port_get_part_number`, which `init.cmake` calls directly.

---

## 8. Debugging tips

- **Check the result yourself.** `build.sh` doesn't stop on a failed compile. Run
  `cmake --build build --target tyos; echo $?` to see the real exit code.
- **Check the image is fresh before flashing.** `ls -l build/src/tyos.elf` should show
  the time of the build you just ran. If a compile fails, the old image stays in place
  and still flashes. In November 2026 this hid a week of failed builds.
- **See every compile error at once:** `cmake --build build --target tyos -- -k` keeps
  going past the first failure.
- **Running cmake outside the scripts** needs the variables that `~/.bashrc` and
  `__init__.sh` normally provide: `T3_DIR`, `TYOS_DIR`, `TYOS_PRESET` (the hostname) and
  `PICO_SDK_PATH`. Without them a reconfigure stops with
  `Unknown CMake command "error"` (TODO §1a).
- **Clean after changing the target:** `rm -rf build` after editing `tyos.env` or
  switching presets.
- **See what was resolved:** read `build/tyos.caps`, `.defs`, `.specs`, `.inc` and
  `.src`, plus `src/common/inc/t3_config_generated.h`.
- **More logging:** `LOG_LEVEL` in `tyos.env` (0 = trace … 7 = fatal) and
  `PRINT_VARS=TRUE`. `beginsection()`/`endsection()` in the CMake output show where
  you are.
- **Python steps run through bash.** A failure in `pre_config` or `post_config` may come
  from `__init__.sh` or `~/.bashrc`, not from Python.
