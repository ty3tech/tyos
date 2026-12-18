# CLAUDE.md

Guidance for Claude Code (and anyone else) working in this repo.

## Orientation

- [README.md](README.md): what tyos is, the repo layout, framework layers, ports,
  configuration, modules and the build design.
- [TODO.md](TODO.md): the consolidated list of open work and known issues, by area.
  Check it before starting on an area.
- [docs/README.md](docs/README.md): where docs live, and conventions.
  [docs/build-system.md](docs/build-system.md) explains how the current build works.
- `docs/notes/`: raw session transcripts and notes. Historical, not maintained.

**Current focus is the rp2 port** (RP2040/RP2350, board set in `tyos.env`). esp32, stm32
and avr are dormant. Don't repair them unless asked, but don't write rp2-only assumptions
into generic code either.

## Rules

- **Dependencies point one way.** Namespace order is in the README's "Framework layers".
  Never add a new include from a lower layer to a higher one. Don't add function
  prototypes to `src/common` unless they're implemented there (see TODO §2).
- **Vendor and SDK code lives only in `src/ports/<port>/`.** Code that is specific to a
  CPU architecture belongs in a shared arch layer (planned, TODO §3), not copied into
  each port.
- **Third-party code in `src/lib` stays unmodified upstream.** Glue and config go next to
  it. Change a library through its own config hooks first, then small patch files. Avoid
  forks.
- **Tooling must work from the command line.** Anything the VSCode extension does must
  call the same scripts and CLI. Never make VSCode settings the only home for a setting.
- **Generated files should go in the build directory.** Don't add new outputs to the
  source tree.

## Build gotchas (until TODO §1 is done)

- `tools/sh/build.sh` can report success when the compile failed. Check the output, or
  run `cmake --build build --target tyos; echo $?`.
- CMake doesn't reconfigure when `tyos.env` changes. Delete `build/` after editing it.
- Every `*.env` file in the repo root is loaded, in name order, and a later one overrides
  `tyos.env`. Don't leave a second one there.
- To build another module: change `INCLUDE_MODULES` in `tyos.env`, delete `build/`,
  configure and build. Run a configure under `timeout`: a hang there has eaten all memory
  before (TODO §1a).
- Environment variables override `-D` cache values (`t3_find_var`).
- `tools/sh/build_os.sh` rewrites two constants in `src/os/core/mem.c`. Don't commit that
  diff along with unrelated work.
- The working tree usually has work in progress across many files. Only stage what
  belongs to the task.

## Documentation

Documentation is a priority for this project and there isn't much yet. Every session
should leave it better:

- Put anything worth keeping in the repo: a component `README.md` next to the code, a
  guide in `docs/`, or an item in `TODO.md`. Don't leave it only in the conversation or
  in Claude's memory.
- When you learn how something works, or the user explains intent or makes a design
  decision, write it into the matching doc, or start a stub and list it in
  `docs/README.md`.
- When code changes behavior that a doc describes, update the doc in the same change.
  Mark which parts are current and which are planned.
- When a TODO item is done, remove it from `TODO.md` (or tick it) and make sure the
  docs match.
