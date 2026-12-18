# tyos documentation

Start with the [project README](../README.md) for the overview. This folder holds the
more detailed documentation.

## Where documentation lives

| What | Where |
| --- | --- |
| Project overview, goals, layout, quick start | [`/README.md`](../README.md) |
| Cross-cutting guides (architecture, build, config…) | `docs/*.md` (this folder) |
| Docs for one component | A `README.md` next to the code, e.g. `src/ports/rp2/README.md`, `src/modules/tests/spi_loopback/README.md` |
| Open work and known issues | [`/TODO.md`](../TODO.md) (temporary, until there's a real tracker) |
| Raw notes and session transcripts | [`docs/notes/`](notes/), named `YYYY-MM-DD-topic.txt`. A historical record, not kept up to date. |
| Code examples | [`docs/examples/`](examples/) |
| Reference links | [`docs/links.txt`](links.txt) |

## Guides

| Guide | Status |
| --- | --- |
| [Build system internals](build-system.md) | ✅ Describes the current build |
| [Result codes (`code_t`)](result-codes.md) | Stub: where the codes are defined, adding one, their names, the error trace, and what the `try` macros log |
| [cli_table](cli-table.md) | ✅ Describes the current code: cells, layout rules, styles, how a table is printed |
| [Runtime modules and processes](runtime-modules.md) | Plan, nothing built: modules as executables on storage, processes with exit codes and standard streams, the binary format, a hosted linux port, the gaps |
| Architecture: namespaces, layering rules, `common` vs `core` | Planned. See README "Framework layers" and TODO §2 |
| Port guide: what a port provides, hooks, board yaml, adding a board | Planned. See README "Ports", TODO §3 and build-system §7 |
| Module guide and `t3_mod.yaml` reference | Planned. See README "Modules" and TODO §6 |
| Config and caps reference | Planned. See README "Configuration" |
| Third-party libraries: layout, patches, adding a library | Planned. See TODO §5 |
| Getting started, per port | Planned. See README "Building today" |

## Component docs

| Component | Doc |
| --- | --- |
| cli commands | [cli-commands.md](cli-commands.md). How to write a command: output to the cli against logging, reporting failures, how help is built, argument macros |
| tsh (the shell) | [src/modules/tsh/README.md](../src/modules/tsh/README.md). The commands, and sessions: where state like the working directory lives and how paths are resolved |
| io layer | [src/os/io/README.md](../src/os/io/README.md). Stub: the DMA channel lifecycle (claim, set up, abort, release), the SPI objects, chip select and transfer rules, what a port has to provide, how to choose whether a read or write waits, and storage (partitions, raw erase/program against `write_at`, littlefs, `blktest`) |
| Displays | [src/os/ic/displays/README.md](../src/os/ic/displays/README.md). Stub: the parts of the display stack, which settings belong to the panel and not the controller, inversion and backlight |
| rp2 port | [src/ports/rp2/README.md](../src/ports/rp2/README.md). Stub: SPI pins, slave mode and the receive path, I2C, and the flash driver (layout, alignment rules, interrupts and the other core) |
| `spi_loopback` test module | [src/modules/tests/spi_loopback/README.md](../src/modules/tests/spi_loopback/README.md): wiring, expected output, how it works |
| `cli_table_test` test module | [src/modules/tests/cli_table_test/README.md](../src/modules/tests/cli_table_test/README.md): running it, expected output, what it checks |

## Conventions

- **Markdown with relative links**, so docs read correctly on GitHub and in the editor.
- **Keep "current" and "planned" apart.** A doc should say clearly whether it describes
  how things work now or how they're meant to work.
- **Update docs in the same change as the code** they describe. When a TODO item is
  done, remove it from `TODO.md` and make sure the relevant doc reflects it.
- **Put information in the most specific place:** a component README before a guide,
  and a guide before the top-level README.
