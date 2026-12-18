#include "t3/modules/cli_table_test/module.h"
#include "t3/str.h"

/*
 * Tests for cli_table (src/os/core/cli_table.c) and the text measuring helpers it is
 * built on (cli_span_len, cli_display_length, cli_extract in src/os/core/cli.c).
 *
 * Every table is printed into a buffer in memory, through a cli whose stream is the
 * capture stream below. That lets the test check what was printed: the number of lines,
 * that every line has the same display width, and that expected text is in it. Each
 * captured table is then written to the log line by line, so it can be looked at as well.
 *
 * The tests run once, when the module starts. See README.md for the expected output.
 */

#define CAPTURE_SIZE 4096
#define LSBLK_ROWS 4
#define LSBLK_COLS 6
#define LSBLK_CELL_LEN 32

static char __capture[CAPTURE_SIZE];
static len_t __capture_len = 0;
static stream_t __capture_stream = {0};
static cli_writer_t __writer = {0};
static cli_t __cli = {0};

static len_t __passed = 0;
static len_t __failed = 0;


/*********************
 ** Capture stream  **
 *********************/
static code_t __capture_write(stream_t *stream, void *pdata, len_t size) {
    // one byte is kept back for a terminator
    if (__capture_len + size >= CAPTURE_SIZE) {
        return CODE_OVERFLOW;
    }
    MEMCPY(__capture + __capture_len, pdata, size);
    __capture_len += size;
    return CODE_SUCCESS;
}

static code_t __capture_write_byte(stream_t *stream, void *b) {
    return __capture_write(stream, b, 1);
}

static bool __capture_can_write(stream_t *stream) {
    return __capture_len + 1 < CAPTURE_SIZE;
}


/*************
 ** Checks  **
 *************/
static bool __check(bool passed, const char *expr, int line) {
    if (passed) {
        __passed++;
    } else {
        __failed++;
        error(CODE_TEST_FAIL, "cli_table_test: FAIL at line %d: %s", line, expr);
    }
    return passed;
}
#define CHECK(_cond) __check((_cond), #_cond, __LINE__)

// number of times needle is in the captured output
static len_t __capture_count(const char *needle) {
    len_t count = 0;
    __capture[__capture_len] = CHAR_TERM;
    for (const char *p = strstr(__capture, needle); p != NULL; p = strstr(p + 1, needle)) {
        count++;
    }
    return count;
}

// Checks the captured table: expected number of lines, and every line as wide as the
// first. Then copies it to the log and empties the capture buffer.
static void __check_capture(const char *title, len_t expect_lines, int line_num) {
    len_t lines = 0;
    int width = -1;
    bool same_width = true;

    // first pass: measure each line
    len_t start = 0;
    for (len_t i = 0; i < __capture_len; i++) {
        if (__capture[i] != CHAR_NEWLINE) {
            continue;
        }
        // an empty line has a width of 0, which a byte limit of 0 can't ask for
        int w = i > start ? cli_display_length(__capture + start, i - start, NULL) : 0;
        if (width < 0) {
            width = w;
        } else if (w != width) {
            same_width = false;
        }
        lines++;
        start = i + 1;
    }
    bool ends_with_newline = start == __capture_len;

    // second pass: show it. each line is terminated in place to pass it to the log.
    info("cli_table_test: %s (%u lines, %d columns)", title, lines, width);
    start = 0;
    log_config_t log_cfg = LOG_CONFIG(
        .print_severity = false
    );
    for (len_t i = 0; i < __capture_len; i++) {
        if (__capture[i] == CHAR_NEWLINE) {
            __capture[i] = CHAR_TERM;
            log_info(&log_cfg, "%s", __capture + start);
            start = i + 1;
        }
    }

    __check(lines == expect_lines, "table has the expected number of lines", line_num);
    __check(same_width, "every line of the table has the same display width", line_num);
    __check(ends_with_newline, "table ends with a newline", line_num);

    __capture_len = 0;
}
#define CHECK_TABLE(_title, _expect_lines) __check_capture(_title, _expect_lines, __LINE__)

static const char *__cell(cli_table_t *table, slen_t row, slen_t col) {
    return table->data + ((len_t)row * table->col_count + col) * table->text_len;
}


/************
 ** Tests  **
 ************/
static void __test_measuring() {
    bool visible = false;
    int bytes = 0;
    char out[32];

    // cli_span_len: one character or one whole escape sequence
    CHECK(cli_span_len("\033[1;39;49mX", &visible) == 10 && !visible);
    CHECK(cli_span_len("├─", &visible) == 3 && visible);
    CHECK(cli_span_len("a", &visible) == 1 && visible);
    CHECK(cli_span_len("\xff" "a", &visible) == 1 && visible);
    CHECK(cli_span_len("", &visible) == 0 && !visible);
    CHECK(cli_span_len(NULL, NULL) == 0);

    // cli_display_length: no limit, a byte limit, a character limit
    CHECK(cli_display_length("\033[1m├─ab\033[m", 0, &bytes) == 4 && bytes == 15);
    CHECK(cli_display_length("├─ab", 4, &bytes) == 1 && bytes == 3);
    CHECK(cli_display_length("├─ab", 6, &bytes) == 2 && bytes == 6);
    CHECK(cli_display_length("├─ab", -3, &bytes) == 3 && bytes == 7);
    CHECK(cli_display_length("", 0, &bytes) == 0 && bytes == 0);
    CHECK(cli_display_length(NULL, 0, NULL) == 0);

    // cli_extract: escape sequences are left out
    CHECK(cli_extract(out, "\033[1m├─ab\033[m", 1, 2) == 2 && strcmp(out, "─a") == 0);
    CHECK(cli_extract(out, "├─ab", 0, 0) == 4 && strcmp(out, "├─ab") == 0);
    CHECK(cli_extract(out, "├─ab", 0, -4) == 1 && strcmp(out, "├") == 0);
    CHECK(cli_extract(NULL, "├─ab", 2, 0) == 2);
    CHECK(cli_extract(out, "ab", 5, 0) == 0 && out[0] == CHAR_TERM);
}

static void __fill_lsblk(cli_table_t *table, ansi_style_t *bold) {
    CHECK(cli_table_row_parse(table, 0, bold, '\t', "NAME\tADDR\tSIZE\tPERM\tTYPE\tMOUNT") == CODE_SUCCESS);
    CHECK(cli_table_row_parsef(table, 1, NULL, '\t', "%s\t0x%x\t%i\t%s\t%s\t%s", "flash0", 0x10000000, 4194304, "110100", "flash", "/") == CODE_SUCCESS);
    CHECK(cli_table_row_parsef(table, 2, NULL, '\t', "├─%s\t0x%x\t%i\t%s\tpart\t%s", "boot", 0, 1048576, "1101", "/") == CODE_SUCCESS);
    // one field short: the last column has to be cleared
    CHECK(cli_table_row_parsef(table, 3, NULL, '\t', "└─%s\t0x%x\t%i\t%s\tpart", "data", 0x100000, 3145728, "1111") == CODE_SUCCESS);
}

static void __test_layouts(ansi_style_t *bold) {
    cli_table_t table;
    // filled with junk first: cli_table_init has to leave every cell empty
    char data[LSBLK_ROWS * LSBLK_COLS * LSBLK_CELL_LEN];
    memset(data, 0xAA, sizeof(data));

    if (!CHECK(cli_table_init(&table, &__cli, LSBLK_ROWS, LSBLK_COLS, LSBLK_CELL_LEN, data) == CODE_SUCCESS)) {
        return;
    }
    CHECK(cli_table_print(&table, NULL) == CODE_SUCCESS);
    CHECK_TABLE("empty table, default config", 4);

    __fill_lsblk(&table, bold);
    CHECK(__cell(&table, 3, 5)[0] == CHAR_TERM);
    CHECK(strncmp(__cell(&table, 0, 0), bold->buf, strlen(bold->buf)) == 0);

    // 4 rows, 2 borders, 3 row separators
    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(.style = &CLI_TABLE_STYLE_FULL_GRID())) == CODE_SUCCESS);
    CHECK(__capture_count("┼") == 3 * 5 && __capture_count("┬") == 5 && __capture_count("┴") == 5);
    CHECK(__capture_count("┌") == 1 && __capture_count("┐") == 1 && __capture_count("└─data") == 1);
    CHECK(__capture_count(bold->buf) == LSBLK_COLS);
    CHECK_TABLE("full grid", 9);

    CHECK(cli_table_print(&table, NULL) == CODE_SUCCESS);
    CHECK_TABLE("no style", 4);

    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(
        .cell_pad_x = 0,
        .style = &CLI_TABLE_STYLE(.col_sep_char = " "),
        .header_style = &CLI_TABLE_STYLE(.row_sep_char = "─"))) == CODE_SUCCESS);
    CHECK_TABLE("header underline only", 5);

    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(
        .style = &CLI_TABLE_STYLE(.border_h = "=", .border_v = "!", .row_sep_char = "-"))) == CODE_SUCCESS);
    CHECK_TABLE("borders and row separators, no column separators", 9);

    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(
        .style = &CLI_TABLE_STYLE(.border_h = "-", .col_sep_char = "|"))) == CODE_SUCCESS);
    CHECK_TABLE("top and bottom border and column separators only", 6);

    // wrapped at 4 columns the rows are 2, 3, 2 and 2 lines tall
    cli_table_halign_t col_align[LSBLK_COLS] = {
        CLI_TABLE_HALIGN_LEFT, CLI_TABLE_HALIGN_RIGHT, CLI_TABLE_HALIGN_RIGHT,
        CLI_TABLE_HALIGN_CENTER, CLI_TABLE_HALIGN_CENTER, CLI_TABLE_HALIGN_LEFT
    };
    cli_table_valign_t row_align[LSBLK_ROWS] = {
        CLI_TABLE_VALIGN_TOP, CLI_TABLE_VALIGN_TOP, CLI_TABLE_VALIGN_MIDDLE, CLI_TABLE_VALIGN_BOTTOM
    };
    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(
        .style = &CLI_TABLE_STYLE_FULL_GRID(.empty_char = "."),
        .text_wrap_len = 4,
        .col_align = col_align,
        .row_align = row_align)) == CODE_SUCCESS);
    CHECK(__capture_count(" .304 ") == 1);      // right aligned second line of "4194304"
    CHECK(__capture_count(" .00. ") == 1);      // centred second line of "110100"
    CHECK(__capture_count(" ..00 ") == 1);      // right aligned third line of "0x10000000"
    CHECK_TABLE("wrap at 4, alignment, empty_char '.'", 5 + 2 + 3 + 2 + 2);

    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(
        .style = &CLI_TABLE_STYLE_FULL_GRID(.padding_char = "_"),
        .cell_pad_x = 2,
        .cell_pad_y = 1)) == CODE_SUCCESS);
    CHECK(__capture_count("__flash0__") == 1);
    CHECK_TABLE("padding 2 by 1, padding_char '_'", 9 + 8);

    CHECK(cli_table_dispose(&table) == CODE_SUCCESS);
    CHECK(table.data == NULL);
}

static void __test_cells(ansi_style_t *bold) {
    cli_table_t table;
    char data[2 * 2 * 8];

    if (!CHECK(cli_table_init(&table, &__cli, 2, 2, 8, data) == CODE_SUCCESS)) {
        return;
    }

    info("cli_table_test: the next 2 warnings and 2 errors are expected");
    // 14 bytes into 7: cut after the last whole character that fits
    CHECK(cli_table_write_cell(&table, 0, 0, "ab├─├─", NULL) == CODE_SUCCESS);
    CHECK(strcmp(__cell(&table, 0, 0), "ab├") == 0);
    // exactly fills the cell
    CHECK(cli_table_write_cell(&table, 0, 1, "1234567", NULL) == CODE_SUCCESS);
    CHECK(strcmp(__cell(&table, 0, 1), "1234567") == 0);
    // the style doesn't fit in 7 bytes and is left out
    CHECK(cli_table_write_cell(&table, 1, 0, "hi", bold) == CODE_SUCCESS);
    CHECK(strcmp(__cell(&table, 1, 0), "hi") == 0);
    // out of range
    CHECK(cli_table_write_cell(&table, 2, 0, "x", NULL) < CODE_SUCCESS);
    CHECK(cli_table_write_cell(&table, 0, 2, "x", NULL) < CODE_SUCCESS);

    // more fields than columns
    CHECK(cli_table_row_parse(&table, 1, NULL, ',', "a,b,c,d") == CODE_SUCCESS);
    CHECK(strcmp(__cell(&table, 1, 0), "a") == 0 && strcmp(__cell(&table, 1, 1), "b") == 0);

    const char *col[2] = { "c0", "c1" };
    CHECK(cli_table_write_col(&table, 1, col, NULL) == CODE_SUCCESS);
    const char *row[2] = { "r0", "r1" };
    CHECK(cli_table_write_row(&table, 1, row, NULL) == CODE_SUCCESS);
    CHECK(strcmp(__cell(&table, 0, 1), "c0") == 0 && strcmp(__cell(&table, 1, 0), "r0") == 0 && strcmp(__cell(&table, 1, 1), "r1") == 0);

    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(.style = &CLI_TABLE_STYLE_FULL_GRID())) == CODE_SUCCESS);
    CHECK_TABLE("small cells", 5);
    CHECK(cli_table_dispose(&table) == CODE_SUCCESS);
}

static void __test_styled_wrap(ansi_style_t *bold) {
    cli_table_t table;

    // one row, buffer allocated by the table
    if (!CHECK(cli_table_init(&table, &__cli, 1, 2, 48, NULL) == CODE_SUCCESS)) {
        return;
    }
    CHECK(cli_table_write_cell(&table, 0, 0, "bold text wrapped", bold) == CODE_SUCCESS);
    CHECK(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(
        .style = &CLI_TABLE_STYLE_FULL_GRID(),
        .text_wrap_len = 6)) == CODE_SUCCESS);
    // the style is turned on again on each of the 3 lines of the cell
    CHECK(__capture_count(bold->buf) == 3);
    CHECK(__capture_count("bold t") == 1 && __capture_count("ext wr") == 1 && __capture_count("apped") == 1);
    CHECK_TABLE("one row, styled cell wrapped at 6", 5);
    CHECK(cli_table_dispose(&table) == CODE_SUCCESS);
}

static void __run_tests() {
    __passed = 0;
    __failed = 0;
    __capture_len = 0;

    ansi_style_t bold;
    ansi_style_init(&bold);
    ansi_style_set(&bold, ANSI_STYLE_BOLD, NULL, NULL);

    info("cli_table_test: starting");
    __test_measuring();
    __test_layouts(&bold);
    __test_cells(&bold);
    __test_styled_wrap(&bold);

    if (__failed == 0) {
        info("cli_table_test: PASS (%u checks passed, 0 failed)", __passed);
    } else {
        error(CODE_TEST_FAIL, "cli_table_test: FAIL (%u checks passed, %u failed)", __passed, __failed);
    }
}


/*************
 ** Module  **
 *************/
code_t cli_table_test_init(module_t *self, module_reg_t *reg) {
    __capture_stream.write = __capture_write;
    __capture_stream.write_byte = __capture_write_byte;
    __capture_stream.can_write = __capture_can_write;

    // the table functions only use the writer's stream, so the writer and the cli are
    // set up by hand here and don't need a real console
    __writer.stream = &__capture_stream;
    __writer.cli = &__cli;
    __cli.writer = &__writer;

    return CODE_SUCCESS;
}

code_t cli_table_test_get_streams(module_t *self, stream_t **send, stream_t **recv) {
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t cli_table_test_start(module_t *self) {
    __run_tests();
    return CODE_SUCCESS;
}

code_t cli_table_test_enable(module_t *self, bool enabled) {
    return CODE_SUCCESS;
}

code_t cli_table_test_update(module_t *self) {
    return CODE_SUCCESS;
}

code_t cli_table_test_stop(module_t *self) {
    return CODE_SUCCESS;
}

code_t cli_table_test_dispose(module_t *self) {
    return CODE_SUCCESS;
}
