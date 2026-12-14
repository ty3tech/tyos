#include "t3/cli.h"
#include "t3/str.h"
#include "t3/text.h"


#if OS_CAPS(CORE_CLI)

/*
 * cli_table: a grid of fixed-size text cells, printed with optional borders, separators,
 * padding, alignment and wrapping. See docs/cli-table.md for the layout rules.
 *
 * The table is printed one terminal line at a time, and each line is built from whole
 * pieces (a border glyph, a run of fill, the text of one cell), never from single screen
 * positions. Only two things need to know about UTF-8 and ANSI escapes: measuring how
 * many columns a cell's text takes up (cli_display_length) and stepping through it one
 * character or escape sequence at a time (cli_span_len).
 */

// used wherever a style leaves a glyph unset but the layout still needs the column
#define __GLYPH_BLANK " "

typedef struct {
    cli_table_t *table;
    cli_table_print_config_t *config;
    // width of the text area of each column in display columns, without padding
    len_t *col_width;
    // most display columns of text on one line of a cell, 0 when wrapping is off
    len_t wrap;
    // the table has a column for the left and right border
    bool vborder;
    // the table has a column between cells for the separator
    bool colsep;
} __table_layout_t;


static inline char *__cell(cli_table_t *self, slen_t row, slen_t col) {
    return self->data + ((len_t)row * self->col_count + col) * self->text_len;
}

/*********************
 ** Storing content **
 *********************/
code_t cli_table_init(cli_table_t *self, cli_t *cli, slen_t row_count, slen_t col_count, len_t text_len, char *data) {
    validate_not_null(self, cli);
    validatecsf(row_count > 0 && col_count > 0 && text_len > 1, CODE_INVALID_SIZE, "cli_table_init: invalid table size: row_count=%d, col_count=%d, text_len=%d", row_count, col_count, text_len);

    self->__data_allocd = false;
    if (data == NULL) {
        data = mem->alloc((len_t)row_count * col_count * text_len);
        validate_alloc(data);
        self->__data_allocd = true;
    }

    self->data = data;
    self->cli = cli;
    self->row_count = row_count;
    self->col_count = col_count;
    self->text_len = text_len;

    // the buffer may be a caller's stack array: make every cell an empty string so that
    // cells which are never written print as blank
    for (slen_t row = 0; row < row_count; row++) {
        for (slen_t col = 0; col < col_count; col++) {
            *__cell(self, row, col) = CHAR_TERM;
        }
    }
    return CODE_SUCCESS;
}

code_t cli_table_dispose(cli_table_t *self) {
    validate_not_null(self);
    if (self->__data_allocd && self->data != NULL) {
        mem->free(self->data);
    }
    self->__data_allocd = false;
    self->data = NULL;
    self->cli = NULL;
    self->row_count = 0;
    self->col_count = 0;
    self->text_len = 0;
    return CODE_SUCCESS;
}

// Stores len bytes of text in a cell (text does not need a terminator), wrapped in the
// style's escape sequences when a style is given and it fits.
static code_t __set_cell(cli_table_t *self, slen_t row, slen_t col, const char *text, len_t len, ansi_style_t *style) {
    validatecsf(row < self->row_count, CODE_INDEX_OUT_OF_RANGE, "cli_table: invalid row index: %d", row);
    validatecsf(col < self->col_count, CODE_INDEX_OUT_OF_RANGE, "cli_table: invalid col index: %d", col);

    char *cell = __cell(self, row, col);
    // bytes available in the cell, leaving one for the terminator
    len_t capacity = self->text_len - 1;
    char revert[16] = "";
    len_t pre_len = 0;
    len_t post_len = 0;

    if (style != NULL && style->buf[0] != CHAR_TERM && len > 0) {
        if (ansi_style_create_revert(style, revert) < CODE_SUCCESS) {
            revert[0] = CHAR_TERM;
        }
        pre_len = strlen(style->buf);
        post_len = strlen(revert);
        if (pre_len + post_len >= capacity) {
            warn("cli_table: style does not fit in cell [%d,%d] and is ignored: style_len=%u, cell_len=%u", row, col, pre_len + post_len, self->text_len);
            pre_len = 0;
            post_len = 0;
        }
    }

    len_t avail = capacity - pre_len - post_len;
    if (len > avail) {
        warn("cli_table: text is too long for cell [%d,%d] and is truncated: text_len=%u, available=%u", row, col, len, avail);
        len = avail;
        // don't cut a UTF-8 character in half: back up while the first byte that would be
        // dropped is a continuation byte
        while (len > 0 && ((unsigned char)text[len] & 0xC0) == 0x80) {
            len--;
        }
    }

    if (pre_len > 0) {
        MEMCPY(cell, style->buf, pre_len);
        cell += pre_len;
    }
    if (len > 0) {
        MEMCPY(cell, text, len);
        cell += len;
    }
    if (post_len > 0) {
        MEMCPY(cell, revert, post_len);
        cell += post_len;
    }
    *cell = CHAR_TERM;

    return CODE_SUCCESS;
}

code_t cli_table_write_cell(cli_table_t *self, slen_t row, slen_t col, const char *text, ansi_style_t *style) {
    validate_not_null(self, text);
    return __set_cell(self, row, col, text, strlen(text), style);
}

code_t cli_table_write_row(cli_table_t *self, slen_t row, const char **text, ansi_style_t *style) {
    validate_not_null(self, text);

    for (slen_t col = 0; col < self->col_count; col++) {
        try_fail(cli_table_write_cell(self, row, col, text[col], style));
    }
    return CODE_SUCCESS;
}

code_t cli_table_write_col(cli_table_t *self, slen_t col, const char **text, ansi_style_t *style) {
    validate_not_null(self, text);

    for (slen_t row = 0; row < self->row_count; row++) {
        try_fail(cli_table_write_cell(self, row, col, text[row], style));
    }
    return CODE_SUCCESS;
}

code_t cli_table_row_parse(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *text) {
    validate_not_null(self, text);

    // one field per column. columns past the last field are cleared, fields past the last
    // column are ignored.
    const char *start = text;
    for (slen_t col = 0; col < self->col_count; col++) {
        const char *end = start;
        while (*end != CHAR_TERM && *end != delimiter) {
            end++;
        }
        try_fail(__set_cell(self, row, col, start, end - start, style));
        start = *end == CHAR_TERM ? end : end + 1;
    }

    return CODE_SUCCESS;
}

code_t cli_table_row_parsev(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *format, va_list args) {
    validate_not_null(self, format);

    char buffer[self->text_len * self->col_count];
    if (vsnprintf(buffer, sizeof(buffer), format, args) < 0) {
        return error(CODE_INVALID_PARAM, "cli_table_row_parsev: failed to format row %d", row);
    }
    return cli_table_row_parse(self, row, style, delimiter, buffer);
}

code_t cli_table_row_parsef(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *format, ...) {
    va_list args;
    va_start(args, format);
    code_t result = cli_table_row_parsev(self, row, style, delimiter, format, args);
    va_end(args);
    return result;
}


/**************
 ** Printing **
 **************/
// Writes a glyph (a terminated string that takes up one display column) count times.
static code_t __put_glyph(cli_table_t *self, const char *glyph, len_t count) {
    if (glyph == NULL || glyph[0] == CHAR_TERM) {
        glyph = __GLYPH_BLANK;
    }

    // collect the copies in a small buffer, so a long run is a few stream writes
    char buf[48];
    len_t glyph_len = strlen(glyph);
    len_t used = 0;

    if (glyph_len > sizeof(buf)) {
        return error(CODE_INVALID_SIZE, "cli_table: glyph is too long: %u bytes", glyph_len);
    }

    while (count > 0) {
        if (used + glyph_len > sizeof(buf)) {
            try_fail(cli_put(self->cli, buf, used));
            used = 0;
        }
        MEMCPY(buf + used, glyph, glyph_len);
        used += glyph_len;
        count--;
    }
    if (used > 0) {
        try_fail(cli_put(self->cli, buf, used));
    }
    return CODE_SUCCESS;
}

// Number of lines the text of a cell takes up. An empty cell still takes up one.
static len_t __line_count(len_t display_len, len_t wrap) {
    if (wrap == 0 || display_len <= wrap) {
        return 1;
    }
    return (display_len + wrap - 1) / wrap;
}

// Writes the visible characters [start, start + count) of a cell. Escape sequences take up
// no columns and are always written, wherever they are in the cell, so each line of a
// wrapped cell turns the cell's style on before its text and off again after it.
static code_t __put_text(cli_table_t *self, const char *cell, len_t start, len_t count) {
    const char *run = NULL;
    const char *s = cell;
    len_t index = 0;

    while (*s != CHAR_TERM) {
        bool visible;
        int len = cli_span_len(s, &visible);
        bool wanted = !visible || (index >= start && index < start + count);

        if (visible) {
            index++;
        }
        // write neighbouring wanted bytes together
        if (wanted && run == NULL) {
            run = s;
        } else if (!wanted && run != NULL) {
            try_fail(cli_put(self->cli, (void *)run, s - run));
            run = NULL;
        }
        s += len;
    }
    if (run != NULL) {
        try_fail(cli_put(self->cli, (void *)run, s - run));
    }
    return CODE_SUCCESS;
}

// Writes a horizontal line: the top border, the bottom border or a row separator.
// left and right are only written when the table has vertical borders, and cross only
// when it has column separators.
static code_t __print_hline(__table_layout_t *layout, const char *left, const char *fill, const char *cross, const char *right) {
    cli_table_t *self = layout->table;

    if (layout->vborder) {
        try_fail(__put_glyph(self, left, 1));
    }
    for (slen_t col = 0; col < self->col_count; col++) {
        if (col > 0 && layout->colsep) {
            try_fail(__put_glyph(self, cross, 1));
        }
        try_fail(__put_glyph(self, fill, layout->col_width[col] + layout->config->cell_pad_x * 2));
    }
    if (layout->vborder) {
        try_fail(__put_glyph(self, right, 1));
    }
    return cli_newline(self->cli->writer, false);
}

// Writes one terminal line of a row. text_line is the line of the row's text area, or
// negative for a line of vertical padding. text_lines is the height of that text area.
static code_t __print_row_line(__table_layout_t *layout, cli_table_style_t *style, slen_t row, int text_line, len_t text_lines) {
    cli_table_t *self = layout->table;
    cli_table_print_config_t *config = layout->config;

    cli_table_valign_t valign = config->row_align != NULL ? config->row_align[row] : CLI_TABLE_VALIGN_DEFAULT;

    if (layout->vborder) {
        try_fail(__put_glyph(self, style->border_v, 1));
    }

    for (slen_t col = 0; col < self->col_count; col++) {
        const char *cell = __cell(self, row, col);
        len_t width = layout->col_width[col];
        len_t display_len = cli_display_length(cell, 0, NULL);
        len_t lines = __line_count(display_len, layout->wrap);

        // which line of this cell's own text is on this line of the row. a cell with fewer
        // lines than the row is moved down by its vertical alignment.
        int line = text_line;
        if (line >= 0) {
            if (valign == CLI_TABLE_VALIGN_MIDDLE) {
                line -= (text_lines - lines) / 2;
            } else if (valign == CLI_TABLE_VALIGN_BOTTOM) {
                line -= text_lines - lines;
            }
        }

        if (col > 0 && layout->colsep) {
            try_fail(__put_glyph(self, style->col_sep_char, 1));
        }

        try_fail(__put_glyph(self, style->padding_char, config->cell_pad_x));
        if (line < 0 || line >= (int)lines) {
            try_fail(__put_glyph(self, style->empty_char, width));
        } else {
            len_t start = line * layout->wrap;
            len_t shown = display_len - start;
            if (layout->wrap > 0 && shown > layout->wrap) {
                shown = layout->wrap;
            }

            // the columns the text doesn't use go before it, after it or both
            cli_table_halign_t halign = config->col_align != NULL ? config->col_align[col] : CLI_TABLE_HALIGN_DEFAULT;
            len_t gap = width - shown;
            len_t before = 0;
            if (halign == CLI_TABLE_HALIGN_RIGHT) {
                before = gap;
            } else if (halign == CLI_TABLE_HALIGN_CENTER) {
                before = gap / 2;
            }

            try_fail(__put_glyph(self, style->empty_char, before));
            try_fail(__put_text(self, cell, start, shown));
            try_fail(__put_glyph(self, style->empty_char, gap - before));
        }
        try_fail(__put_glyph(self, style->padding_char, config->cell_pad_x));
    }

    if (layout->vborder) {
        try_fail(__put_glyph(self, style->border_v, 1));
    }
    return cli_newline(self->cli->writer, false);
}

code_t cli_table_print(cli_table_t *self, cli_table_print_config_t *config) {
    validate_not_null(self);
    validate_not_null(self->cli, self->data);

    cli_table_print_config_t def_config = { CLI_TABLE_PRINT_CONFIG_DEFAULT };
    cli_table_style_t def_style = { __CLI_TABLE_STYLE_DEFAULT };
    if (config == NULL) {
        config = &def_config;
    }
    // the first row is the header and uses header_style, which defaults to style
    cli_table_style_t *style = config->style != NULL ? config->style : &def_style;
    cli_table_style_t *hstyle = config->header_style != NULL ? config->header_style : style;

    len_t col_width[self->col_count];
    __table_layout_t layout = {
        .table = self,
        .config = config,
        .col_width = col_width,
        .wrap = config->text_wrap_len,
        // a border or separator in either style gives the column to both, so the header
        // and the body always line up. the style without the glyph prints a blank there.
        .vborder = style->border_v != NULL || hstyle->border_v != NULL,
        .colsep = style->col_sep_char != NULL || hstyle->col_sep_char != NULL,
    };

    /* measure: a column is as wide as its widest cell, limited by the wrap length */
    for (slen_t col = 0; col < self->col_count; col++) {
        col_width[col] = 0;
        for (slen_t row = 0; row < self->row_count; row++) {
            len_t display_len = cli_display_length(__cell(self, row, col), 0, NULL);
            if (layout.wrap > 0 && display_len > layout.wrap) {
                display_len = layout.wrap;
            }
            if (display_len > col_width[col]) {
                col_width[col] = display_len;
            }
        }
    }

    /* print */
    if (hstyle->border_h != NULL) {
        try_fail(__print_hline(&layout,
            _FIRST_(hstyle->border_tl, hstyle->border_h),
            hstyle->border_h,
            _FIRST_(hstyle->border_hb, hstyle->border_h),
            _FIRST_(hstyle->border_tr, hstyle->border_h)));
    }

    for (slen_t row = 0; row < self->row_count; row++) {
        cli_table_style_t *s = row == 0 ? hstyle : style;

        // the row is as tall as its tallest cell
        len_t text_lines = 1;
        for (slen_t col = 0; col < self->col_count; col++) {
            len_t lines = __line_count(cli_display_length(__cell(self, row, col), 0, NULL), layout.wrap);
            if (lines > text_lines) {
                text_lines = lines;
            }
        }

        for (slen_t i = 0; i < config->cell_pad_y; i++) {
            try_fail(__print_row_line(&layout, s, row, -1, text_lines));
        }
        for (len_t line = 0; line < text_lines; line++) {
            try_fail(__print_row_line(&layout, s, row, line, text_lines));
        }
        for (slen_t i = 0; i < config->cell_pad_y; i++) {
            try_fail(__print_row_line(&layout, s, row, -1, text_lines));
        }

        // the separator under a row belongs to that row's style, so a header style with a
        // row separator and a body style without one gives a single line under the header
        if (row < self->row_count - 1 && s->row_sep_char != NULL) {
            try_fail(__print_hline(&layout,
                _FIRST_(s->border_vr, s->border_v),
                s->row_sep_char,
                _FIRST_(s->cell_intersect, s->row_sep_char),
                _FIRST_(s->border_vl, s->border_v)));
        }
    }

    cli_table_style_t *last = self->row_count == 1 ? hstyle : style;
    if (last->border_h != NULL) {
        try_fail(__print_hline(&layout,
            _FIRST_(last->border_bl, last->border_h),
            last->border_h,
            _FIRST_(last->border_ht, last->border_h),
            _FIRST_(last->border_br, last->border_h)));
    }

    return CODE_SUCCESS;
}

#endif
