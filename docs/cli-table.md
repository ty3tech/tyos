# cli_table: printing tables to a cli

`cli_table_t` holds a grid of short text cells and prints it with optional borders,
separators, padding, alignment and wrapping. The code is in
[`src/os/core/cli_table.c`](../src/os/core/cli_table.c), the types and style macros in
[`src/os/core/inc/t3/cli.h`](../src/os/core/inc/t3/cli.h). `lsblk`
([`src/modules/tsh/fs/lsblk.c`](../src/modules/tsh/fs/lsblk.c)) is the first user.

Everything here describes the current code.

## Use

```c
cli_table_t table;
char data[ROWS * COLS * CELL_LEN];              // or pass NULL to have it allocated
try_fail(cli_table_init(&table, cli, ROWS, COLS, CELL_LEN, data));

cli_table_row_parse(&table, 0, bold, '\t', "NAME\tSIZE");          // row 0 is the header
cli_table_row_parsef(&table, 1, NULL, '\t', "%s\t%u", name, size);
cli_table_write_cell(&table, 2, 0, "one cell", NULL);

cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(.style = &CLI_TABLE_STYLE_FULL_GRID()));
cli_table_dispose(&table);
```

```
┌────────┬────────────┬─────────┐
│ NAME   │ ADDR       │ SIZE    │
├────────┼────────────┼─────────┤
│ FLASH  │ 0x10000000 │ 4194304 │
├────────┼────────────┼─────────┤
│ └─STOR │ 0x103fc000 │ 16384   │
└────────┴────────────┴─────────┘
```

## Cells

- Each cell is `text_len` bytes, terminator included. Cells start empty, and a cell that
  is never written prints as blank.
- Text is UTF-8. Text that doesn't fit is cut at a character boundary, with a warning.
- A cell written with an `ansi_style_t` stores the style's escape sequence before the text
  and its revert sequence after it, **inside the cell**. They use up cell bytes
  (13 for bold), so size `text_len` for them. A style that leaves no room for text is
  dropped with a warning. The style object is copied from, not kept: it can be changed and
  reused for the next row.
- `slen_t` is 8 bits, so a table has at most 255 rows and 255 columns.

## Layout

- A column is as wide as its widest cell, counted in display columns: one per UTF-8
  character, none for ANSI escape sequences. Wide characters (CJK, most emoji) and
  combining marks are counted as one column, which is wrong for them.
- `text_wrap_len` limits the text of every cell to that many columns per line. Longer
  text continues on the next line of the row, cut at the limit (not at word
  boundaries). A row is as tall as its tallest cell. A styled cell that wraps is styled
  on each of its lines.
- `cell_pad_x` adds columns of `padding_char` on each side of a cell, `cell_pad_y` adds
  lines above and below a row.
- `col_align` (one entry per column) puts the unused columns after the text, before it
  or on both sides, filled with `empty_char`. `row_align` (one entry per row) does the
  same for cells with fewer lines than their row.

## Styles

A `cli_table_style_t` is a set of glyphs. Each is a terminated string that takes up one
display column, or `NULL`:

| Field | Draws | `NULL` means |
| --- | --- | --- |
| `border_h` | top and bottom border line | no top or bottom border |
| `border_v` | left and right border | no left or right border |
| `row_sep_char` | line between rows | rows directly under each other |
| `col_sep_char` | line between columns | nothing between cells but their padding |
| `border_tl` `border_tr` `border_bl` `border_br` | corners | `border_h` |
| `border_hb`, `border_ht` | where a column separator meets the top, bottom border | `border_h` |
| `border_vr`, `border_vl` | where a row separator meets the left, right border | `border_v` |
| `cell_intersect` | where a row separator crosses a column separator | `row_sep_char` |
| `padding_char`, `empty_char` | padding, unused part of the text area | space |

`CLI_TABLE_STYLE(...)` starts from no glyphs at all, `CLI_TABLE_STYLE_FULL_GRID(...)` from
a full box-drawing grid. Both take field overrides.

`header_style` is used for the first row, the top border and the separator under the
first row. It defaults to `style`. The separator under any row comes from that row's
style, so a header style with only `row_sep_char` set, over a body style without one,
gives the plain "underlined header" look. If only one of the two styles has vertical
borders or column separators, the other prints blanks in those columns so the rows still
line up.

## How it prints

One terminal line at a time, each built from whole pieces: a glyph, a run of one glyph,
or the text of one cell. There are two kinds of line:

- a horizontal line (top border, row separator, bottom border): left glyph, then for each
  column a run of the fill glyph with a crossing glyph between columns, then right glyph
- a line of a row: border, then for each column padding, fill, text, fill, padding, with
  the separator between columns, then border

Nothing in the printing code indexes text by screen position. The only two places that
know about UTF-8 and escape sequences are `cli_display_length` (how many columns a
string takes) and `cli_span_len` (length of the next character or escape sequence), both
in `cli.c`.

## Terminals

The box characters are 3 bytes each in UTF-8, and the serial terminal has to put them back
together. A terminal that decodes each chunk of received bytes on its own turns a
character that was split between two chunks into two or three `�`, in different places on
each run. The VSCode Serial Monitor showed this on 2026-12-14, while the bytes read from
the same port with pyserial were valid UTF-8. To tell the two apart, read the port with
something else (`python3 -m serial.tools.miniterm /dev/ttyACM0 115200`, `tio`, `picocom`).
A style made of ASCII glyphs (`-`, `|`, `+`) avoids the problem on such a terminal.

## Testing

[`src/modules/tests/cli_table_test`](../src/modules/tests/cli_table_test/README.md) runs on
the board: it prints tables into a buffer, checks the line count and the width of every
line, and logs the result.
