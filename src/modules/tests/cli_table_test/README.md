# cli_table test

Checks the `cli_table` functions ([`src/os/core/cli_table.c`](../../../os/core/cli_table.c),
described in [docs/cli-table.md](../../../../docs/cli-table.md)) and the text measuring
helpers they are built on (`cli_span_len`, `cli_display_length`, `cli_extract`). It needs
no wiring: any board with the log on a serial port will do.

> **Status (2026-12-14):** passes on a Pico 2, 93 checks.

## Running it

Set `INCLUDE_MODULES=src/modules/tests/cli_table_test` in `tyos.env`, delete `build/`,
build and flash. The tests run once when the module starts, and the result is in the log.

## What you should see

Each table is logged with a title, then a summary line:

```text
[INFO]: cli_table_test: starting
...
[INFO]: cli_table_test: full grid (9 lines, 58 columns)
[INFO]: ┌────────┬────────────┬─────────┬────────┬───────┬───────┐
[INFO]: │ NAME   │ ADDR       │ SIZE    │ PERM   │ TYPE  │ MOUNT │
[INFO]: ├────────┼────────────┼─────────┼────────┼───────┼───────┤
[INFO]: │ flash0 │ 0x10000000 │ 4194304 │ 110100 │ flash │ /     │
...
[INFO]: cli_table_test: PASS (93 checks passed, 0 failed)
```

A failed check is logged as an error with the line number in `cli_table_test.c` and the
expression that was false, and the summary line becomes `FAIL` with the counts.

Two warnings and two errors from `cli_table` itself are expected, right after the line
`the next 2 warnings and 2 errors are expected`: the test writes text and a style that
don't fit in a cell, and uses a row and a column that don't exist.

If the box characters come out as `?` or `�` here and there, check the terminal before
the code: see "Terminals" in [docs/cli-table.md](../../../../docs/cli-table.md#terminals).

## What it checks

| Group | Checks |
| --- | --- |
| Measuring | `cli_span_len` on characters, escape sequences, invalid bytes and the end of a string. `cli_display_length` with no limit, a byte limit and a character limit. `cli_extract` with a start, a character limit and a byte limit |
| Layouts | One 4 by 6 table printed 8 ways: empty, full grid, no style, header underline only, borders without column separators, column separators without side borders, wrapped with alignment, padded |
| Cells | Text cut at a character boundary, text that exactly fills a cell, a style that doesn't fit, indexes out of range, a row with more fields than columns, a row with fewer, `cli_table_write_row` and `cli_table_write_col` |
| Styled wrap | A bold cell wrapped over 3 lines has the style turned on for each line. Uses a buffer allocated by the table |

For every printed table it checks the number of lines, that every line has the same
display width, and that the output ends with a newline. Some tables are also searched
for text that has to be there (for example a right-aligned second line of a wrapped cell).

## How it works

- The tables are not printed to the console. The module builds a `cli_t` by hand whose
  writer points at a small stream that appends to a 4 KB buffer. The table functions only
  use the writer's stream, so nothing else needs setting up.
- After a table is checked, the buffer is written to the log one line at a time, so the
  result can also be looked at.
- `t3_mod.yaml` sets `io.INIT_UART_PINS: false`. On the rp2 the log leaves through the
  sdk's stdio on UART 0 (GPIO0/1), and with the default (`true`) those pins are set up
  as plain GPIO during board start-up and the log stops there.

## Adding a check

Add a `CHECK(condition)` in one of the `__test_*` functions in `cli_table_test.c`, or a
new function called from `__run_tests`. After a `cli_table_print`, call
`CHECK_TABLE("title", expected_lines)`: it checks, logs and empties the capture buffer.
