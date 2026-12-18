#pragma once


#include "t3_common.h"
#include "t3/core.h"
#include "t3/component.h"
#include "t3/core/time.h"
#include "t3/core/bin.h"
#include "t3/core/stream.h"
#include "t3/containers/stack.h"
#include "t3/containers/queue.h"


#if OS_CAPS(CORE_CLI)



/******** ANSI *********/
// https://gist.github.com/fnky/458719343aabd01cfb17a3a4f7296797

#define ANSI_ESCAPE_CHAR '\033'
#define ANSI_ESCAPE "\033"
#define ANSI_CSI "[" 
#define ANSI_DCS "P"
#define ANSI_OSC "]"
#define ANSI_SEP ";"
#define ANSI_RESET "0"

#define ANSI_GRAPHICS_BEGIN ANSI_ESCAPE ANSI_CSI
#define ANSI_GRAPHICS_END "m"
#define ANSI_GRAPHICS_END_CHAR 'm'
#define ANSI_STYLE_NONE "0"
#define ANSI_STYLE_BOLD "1"
#define ANSI_STYLE_BOLD_RESET "22"
#define ANSI_STYLE_DIM "2"
#define ANSI_STYLE_DIM_RESET "22"
#define ANSI_STYLE_ITALIC "3"
#define ANSI_STYLE_ITALIC_RESET "23"
#define ANSI_STYLE_UNDERLINE "4"
#define ANSI_STYLE_DOUBLE_UNDERLINE "21"
#define ANSI_STYLE_UNDERLINE_RESET "24"
#define ANSI_STYLE_BLINK "5"
#define ANSI_STYLE_BLINK_RESET "25"
#define ANSI_STYLE_REVERSE "7"
#define ANSI_STYLE_REVERSE_RESET "27"
#define ANSI_STYLE_HIDDEN "8"
#define ANSI_STYLE_HIDDEN_RESET "28"
#define ANSI_STYLE_STRIKE "9"
#define ANSI_STYLE_STRIKE_RESET "29"

#define ANSI_FG_BLACK "30"
#define ANSI_FG_BRIGHT_BLACK "90"
#define ANSI_FG_RED "31"
#define ANSI_FG_BRIGHT_RED "91"
#define ANSI_FG_GREEN "32"
#define ANSI_FG_BRIGHT_GREEN "92"
#define ANSI_FG_YELLOW "33"
#define ANSI_FG_BRIGHT_YELLOW "93"
#define ANSI_FG_BLUE "34"
#define ANSI_FG_BRIGHT_BLUE "94"
#define ANSI_FG_MAGENTA "35"
#define ANSI_FG_BRIGHT_MAGENTA "95"
#define ANSI_FG_CYAN "36"
#define ANSI_FG_BRIGHT_CYAN "96"
#define ANSI_FG_WHITE "37"
#define ANSI_FG_BRIGHT_WHITE "97"
#define ANSI_FG_DEFAULT "39"

#define ANSI_BG_BLACK "40"
#define ANSI_BG_BRIGHT_BLACK "100"
#define ANSI_BG_RED "41"
#define ANSI_BG_BRIGHT_RED "101"
#define ANSI_BG_GREEN "42"
#define ANSI_BG_BRIGHT_GREEN "102"
#define ANSI_BG_YELLOW "43"
#define ANSI_BG_BRIGHT_YELLOW "103"
#define ANSI_BG_BLUE "44"
#define ANSI_BG_BRIGHT_BLUE "104"
#define ANSI_BG_MAGENTA "45"
#define ANSI_BG_BRIGHT_MAGENTA "105"
#define ANSI_BG_CYAN "46"
#define ANSI_BG_BRIGHT_CYAN "106"
#define ANSI_BG_WHITE "47"
#define ANSI_BG_BRIGHT_WHITE "107"
#define ANSI_BG_DEFAULT "49"

#define ANSI_FG_CODE "38"
#define ANSI_BG_CODE "48"
#define ANSI_256_CODE "5" /* ESC[38;5;{ID} */
#define ANSI_RGB_CODE "2" /* ESC[38;2;{r};{g};{b} */
#define ANSI_FG_256(_id) ANSI_FG_CODE ANSI_SEP ANSI_256_CODE ANSI_SEP #_id
#define ANSI_BG_256(_id) ANSI_BG_CODE ANSI_SEP ANSI_256_CODE ANSI_SEP #_id
#define ANSI_FG_RGB(_r, _g, _b) ANSI_FG_CODE ANSI_SEP ANSI_RGB_CODE ANSI_SEP #_r ";" #_b ";" #_g
#define ANSI_BG_RGB(_r, _g, _b) ANSI_BG_CODE ANSI_SEP ANSI_RGB_CODE ANSI_SEP #_r ";" #_b ";" #_g


// longest line the reader accepts, without the terminator. more input rings the bell.
#define CLI_READER_LINE_MAX 255
#define CLI_ARG_MAX_LEN 256

typedef struct __cli_writer cli_writer_t;
typedef struct __cli_reader cli_reader_t;
typedef struct __cli_cmd cli_cmd_t;
typedef struct __cli cli_t;


typedef enum {
    CLI_LINE_ENDING_NONE,
    CLI_LINE_ENDING_NULL,
    CLI_LINE_ENDING_CR,
    CLI_LINE_ENDING_LF,
    // input: CR, LF and CR LF each end one line (the LF of a CR LF pair is dropped)
    CLI_LINE_ENDING_CRLF,
    CLI_LINE_ENDING_ANY = CLI_LINE_ENDING_CRLF,
} cli_line_ending_t;


typedef struct {
    const char *mode;
    const char *fg_color;
    const char *bg_color;
    char buf[64];
} ansi_style_t;

typedef struct {
    stream_t *stream;
    cli_writer_t *cli;
    ansi_style_t def_style;
    ansi_style_t styles[4];
    stack_t style_stack;
    bool auto_flush;
    bool auto_newline;
    // log_severity_t severity;
    // code_t code;
} ansi_log_t;

typedef struct {
    const char *open;
    const char *close;
    const char *walls;
    bool newline_before;
    bool newline_after;
} cli_heading_t;

typedef struct {
    ansi_log_t *ansi;
    bool auto_newline;
    bool auto_flush;
    cli_heading_t *heading_styles[3];
} md_writer_t;

typedef struct __cli_writer {
    cli_t *cli;
    stream_t *stream;
    uint16_t width;
    ansi_log_t ansi;
#if OS_CAPS(CORE_MARKDOWN)
    md_writer_t md;
#endif
    bool auto_terminate;
    bool auto_newline;
    void(*write)(cli_writer_t *self, char *format, ...);
} cli_writer_t;

typedef struct {
    uint16_t width;
    bool auto_terminate;
    bool auto_newline;
    bool auto_flush;
    bool claim_stream;
} cli_writer_config_t;
#define CLI_WRITER_CONFIG_DEFAULT \
    .width = 128, \
    .auto_terminate = true, \
    .auto_newline = true, \
    .auto_flush = true, \
    .claim_stream = false
#define CLI_WRITER_CONFIG(...) CONFIG(cli_writer_config_t, CLI_WRITER_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


typedef enum {
    CLI_ARG_FLAG_NONE = 0,
    CLI_ARG_FLAG_REQUIRED = 1,
    CLI_ARG_FLAG_POSITIONAL = 2,
    CLI_ARG_FLAG_NO_VALUE = 4,
    CLI_ARG_FLAG_SINGLE_VALUE = 8,
    CLI_ARG_FLAG_MULTI_VALUES = 16,
} cli_arg_flag_t;

typedef enum {
    CLI_ARG_VALUE_NONE = CLI_ARG_FLAG_NO_VALUE,
    CLI_ARG_VALUE_SINGLE = CLI_ARG_FLAG_SINGLE_VALUE,
    CLI_ARG_VALUE_MULTI = CLI_ARG_FLAG_MULTI_VALUES,
} cli_arg_value_t;


typedef struct {
    char *name;
    char **args;
    mlen_t arg_count;
} cli_msg_t;

typedef code_t (*cli_cmd_parser_t)(cli_msg_t *cmd);

#define CLI_ARG7(_name, _required, _flags, _desc, _usage, _help, _default, _valid, ...) ((cli_cmd_arg_info_t){ \
    .long_name = _name, \
    .short_name = NULL, \
    .datatype = DATATYPE_STRING, \
    .description = _desc, \
    .flags = CLI_ARG_FLAG_NONE | (_required ? CLI_ARG_FLAG_REQUIRED : 0) | _flags, \
    .usage = _usage, \
    .help = _help, \
    .default_value = _default, \
    .valid_values = _valid \
    OPT_VARGS(__VA_ARGS__) \
})
#define CLI_ARG6(_name, _required, _flags, _desc, _usage, _help, _default, ...) CLI_ARG7(_name, _required, _flags, _desc, _usage, _help, _default, NULL, __VA_ARGS__)
#define CLI_ARG5(_name, _required, _flags, _desc, _usage, _help, ...) CLI_ARG6(_name, _required, _flags, _desc, _usage, _help, NULL, __VA_ARGS__)
#define CLI_ARG4(_name, _required, _flags, _desc, _usage, ...) CLI_ARG5(_name, _required, _flags, _desc, _usage, NULL, __VA_ARGS__)
#define CLI_ARG3(_name, _required, _flags, _desc, ...) CLI_ARG4(_name, _required, _flags, _desc, NULL, __VA_ARGS__)
#define CLI_ARG2(_name, _required, _flags, ...) CLI_ARG3(_name, _required, _flags, NULL, __VA_ARGS__)
#define CLI_ARG1(_name, _required, ...) CLI_ARG2(_name, _required, CLI_ARG_FLAG_SINGLE_VALUE, __VA_ARGS__)

#define CLI_ARG_DEFAULT(_value) .default_value = _value
#define CLI_ARG_VALID(_value1, ...) .valid_values = ((const char *[]){ _value1 OPT_VARGS(__VA_ARGS__), NULL })
#define CLI_ARG_VALID_BOOL() .valid_values = ((const char *[]){ "0", "1", "false", "true", NULL })
#define CLI_ARG_SHORT(_name) .short_name = _name
#define CLI_ARG_DATATYPE(_datatype) .datatype = _datatype


#define CLI_ARG_FLAG(_name, ...) CLI_ARG2(_name, false, CLI_ARG_VALUE_NONE, .datatype = DATATYPE_BOOL, CLI_ARG_VALID_BOOL(), __VA_ARGS__)
#define CLI_ARG_POS(_name, ...) CLI_ARG2(_name, true, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, __VA_ARGS__)
#define CLI_ARG(_name, ...) CLI_ARG1(_name, false, __VA_ARGS__)


typedef struct {
    const char *long_name;
    const char *short_name;
    cli_arg_flag_t flags;
    datatype_t datatype;
    const char *description;
    const char *usage;
    const char *help;
    const char *default_value;
    const char **valid_values;
} cli_cmd_arg_info_t;

typedef struct {
    const char *name;
    const char *description;
    const char *usage;
    const char *help;
    mlen_t impl_size;
    code_t (*parse_cmd)(cli_cmd_t *cmd, impl_t impl);
    code_t (*invoke_cmd)(impl_t impl);
    slen_t arg_count;
    cli_cmd_arg_info_t args[];
} cli_cmd_info_t;

typedef struct __cli_cmd {
    cli_cmd_info_t *info;
    cli_t *cli;
    hashtable_t args;
    component_log_t log;
    impl_t impl;
    // set by cli_cmd_fail: the user has been told on the cli why the command failed
    bool error_reported;
} cli_cmd_t;


typedef enum {
    CLI_TABLE_HALIGN_LEFT,
    CLI_TABLE_HALIGN_CENTER,
    CLI_TABLE_HALIGN_RIGHT,
    CLI_TABLE_HALIGN_DEFAULT = CLI_TABLE_HALIGN_LEFT,
} cli_table_halign_t;

typedef enum {
    CLI_TABLE_VALIGN_TOP,
    CLI_TABLE_VALIGN_MIDDLE,
    CLI_TABLE_VALIGN_BOTTOM,
    CLI_TABLE_VALIGN_DEFAULT = CLI_TABLE_VALIGN_TOP
} cli_table_valign_t;

typedef struct __cli_table {
    cli_t *cli;
    // maximum length of text each cell in the table can hold including the null terminator
    len_t text_len;
    slen_t row_count;
    slen_t col_count;
    bool __data_allocd;
    char *data;
} cli_table_t;

// The glyphs a table is drawn with. Each one is a terminated UTF-8 string that takes up
// one display column, or NULL to leave that part of the table out (see docs/cli-table.md).
typedef struct {
    char *border_h; // top and bottom border line. NULL: no top or bottom border
    char *border_ht; // on the bottom border, where a column separator joins it from above (default border_h)
    char *border_hb; // on the top border, where a column separator joins it from below (default border_h)
    char *border_v; // left and right border. NULL: no left or right border
    char *border_vl; // on the right border, where a row separator joins it from the left (default border_v)
    char *border_vr; // on the left border, where a row separator joins it from the right (default border_v)
    char *border_tl; // top-left corner (default border_h)
    char *border_tr; // top-right corner (default border_h)
    char *border_bl; // bottom-left corner (default border_h)
    char *border_br; // bottom-right corner (default border_h)
    char *row_sep_char; // line between rows. NULL: no line between rows
    char *col_sep_char; // line between columns. NULL: no column between cells
    char *cell_intersect; // where a row separator crosses a column separator (default row_sep_char)
    char *padding_char; // fills the padding around the text area of a cell (default space)
    char *empty_char; // fills the part of the text area the text doesn't use (default space)
} cli_table_style_t;
#define __CLI_TABLE_STYLE_FULL_GRID \
    .border_h = "─", \
    .border_ht = "┴", \
    .border_hb = "┬", \
    .border_v = "│", \
    .border_vl = "┤", \
    .border_vr = "├", \
    .row_sep_char = "─", \
    .col_sep_char = "│", \
    .cell_intersect = "┼", \
    .border_tl = "┌", \
    .border_tr = "┐", \
    .border_bl = "└", \
    .border_br = "┘", \
    .padding_char = " ", \
    .empty_char = " "
#define __CLI_TABLE_STYLE_ASCII \
    .border_h = "-", \
    .border_ht = "+", \
    .border_hb = "+", \
    .border_v = "|", \
    .border_vl = "+", \
    .border_vr = "+", \
    .row_sep_char = "-", \
    .col_sep_char = "|", \
    .cell_intersect = "+", \
    .border_tl = "+", \
    .border_tr = "+", \
    .border_bl = "+", \
    .border_br = "+", \
    .padding_char = " ", \
    .empty_char = " "
#define __CLI_TABLE_STYLE_DEFAULT \
    .border_h = NULL, \
    .border_ht = NULL, \
    .border_hb = NULL, \
    .border_v = NULL, \
    .border_vl = NULL, \
    .border_vr = NULL, \
    .row_sep_char = NULL, \
    .col_sep_char = NULL, \
    .cell_intersect = NULL, \
    .border_tl = NULL, \
    .border_tr = NULL, \
    .border_bl = NULL, \
    .border_br = NULL, \
    .padding_char = " ", \
    .empty_char = " "
#define CLI_TABLE_STYLE(...) CONFIG(cli_table_style_t, __CLI_TABLE_STYLE_DEFAULT OPT_VARGS(__VA_ARGS__))
#define CLI_TABLE_STYLE_FULL_GRID(...) CONFIG(cli_table_style_t, __CLI_TABLE_STYLE_FULL_GRID OPT_VARGS(__VA_ARGS__))
#define CLI_TABLE_STYLE_ASCII(...) CONFIG(cli_table_style_t, __CLI_TABLE_STYLE_ASCII OPT_VARGS(__VA_ARGS__))

typedef struct {
    // columns of padding_char on each side of the text area of a cell
    slen_t cell_pad_x;
    // lines of padding above and below the text area of a row
    slen_t cell_pad_y;
    // one entry per column, or NULL to align every column left
    cli_table_halign_t *col_align;
    // one entry per row, or NULL to align every row to the top
    cli_table_valign_t *row_align;
    // most display columns of text on one line of a cell. longer text continues on the
    // next line of the row. 0 turns wrapping off.
    len_t text_wrap_len;
    // glyphs for the table. NULL: no borders or separators
    cli_table_style_t *style;
    // glyphs for the first row, the top border and the separator under the first row.
    // NULL: the same as style
    cli_table_style_t *header_style;
} cli_table_print_config_t;
#define CLI_TABLE_PRINT_CONFIG_DEFAULT \
    .cell_pad_x = 1, \
    .cell_pad_y = 0, \
    .col_align = NULL, \
    .row_align = NULL, \
    .text_wrap_len = 0, \
    .style = NULL, \
    .header_style = NULL
#define CLI_TABLE_PRINT_CONFIG(...) CONFIG(cli_table_print_config_t, CLI_TABLE_PRINT_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

/*
 * Reads lines from a stream and turns them into commands. See docs/cli-commands.md,
 * "The terminal".
 *
 * All of it runs in task context: with auto_update the reader polls its stream once a
 * frame from a timed function, without it the owner calls cli_reader_update(). Nothing
 * runs in the interrupt of the stream, that one only has to buffer what it receives.
 */
typedef struct __cli_reader {
    cli_t *cli;
    stream_t *stream;
    // [sender] cli_reader_t* [args] cli_msg_t*
    event_t on_msg;
    // [sender] cli_reader_t* [args] cli_cmd_t*
    event_t on_cmd;
    // [sender] cli_reader_t* [args] cli_cmd_t*
    event_t on_invalid_cmd;
    // [sender] cli_reader_t* [args] cli_msg_t*
    event_t on_unknown_msg;
    queue_t cmd_queue;
    // the line being typed: line_len bytes, room for CLI_READER_LINE_MAX and a terminator
    char *line;
    len_t line_len;
    // position in an escape sequence that is being skipped (0: not in one)
    uint8_t esc_state;
    // the last byte was a CR that ended a line, a LF right after it belongs to it
    bool last_was_cr;
    bool prompt_shown;
    // While this is set, the terminal belongs to something else than the command line (a
    // program in the foreground): what is typed is written to this stream as it comes,
    // no line editing, no commands, no prompt. See cli_reader_redirect_input.
    stream_t *input_sink;
    // Ctrl-C while the input is redirected. [sender] cli_reader_t*
    event_t on_interrupt;
    cli_line_ending_t line_ending;
    bool auto_newline;
    bool auto_terminate;
    bool auto_parse_cmds;
    bool auto_invoke_cmds;
    timed_func_t timed_func;
} cli_reader_t;

typedef struct {
    cli_line_ending_t line_ending;
    // poll the stream once a frame from a timed function. if false, the owner calls
    // cli_reader_update() from its own loop.
    bool auto_update;
    bool auto_newline;
    bool auto_terminate;
    bool auto_parse_cmds;
    bool auto_invoke_cmds;
    bool claim_stream;
} cli_reader_config_t;

#define CLI_READER_CONFIG_DEFAULT \
    .line_ending = CLI_LINE_ENDING_LF, \
    .auto_update = true, \
    .auto_newline = true, \
    .auto_terminate = true, \
    .auto_parse_cmds = true, \
    .auto_invoke_cmds = false, \
    .claim_stream = false
#define CLI_READER_CONFIG(...) CONFIG(cli_reader_config_t, CLI_READER_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct {
    istream_log_writer_t base;
    cli_writer_t *cli;
} icli_log_writer_t;

// TODO: implement more of the writer/reader functions on the cli_t, and make them
// instance methods on the reader/writer structs to allow different implementations
typedef struct __cli {
    debug_name()
    cli_reader_t *reader;
    cli_writer_t *writer;
    icli_log_writer_t log_writer;
    // Write what is typed back to the output and handle backspace, ^C and ^U, like a
    // terminal expects from the far end. Leave it off when a program talks to the cli.
    // Can be changed at any time.
    bool echo;
    // Printed when the cli is ready for the next line, e.g. "> ". NULL for none.
    const char *prompt;
    // Optional: gets every command line before the commands do, split into its name and
    // words. Return CODE_UNHANDLED to let it run as a plain command, anything else if the
    // line was dealt with (also when that failed: say so on the cli). This is how a shell
    // adds pipes and programs that are not registered commands.
    code_t (*dispatch)(struct __cli *cli, cli_msg_t *msg);
    // for whoever owns the cli
    void *owner;
} cli_t;



extern cli_heading_t cli_heading1;
extern cli_heading_t cli_heading2;
extern cli_heading_t cli_heading3;


ansi_style_t *ansi_style_take();
void ansi_style_init(ansi_style_t *style);
void ansi_style_set(ansi_style_t *style, const char *mode, const char *fg_color, const char *bg_color);
code_t ansi_style_create_revert(ansi_style_t *style, char revert_buf[16]);
char *ansi_style_revert(ansi_style_t *style, ansi_style_t *revert_to);
char *ansi_style_revert_mode(ansi_style_t *style);
void ansi_style_reset(ansi_style_t *style);
void ansi_style_dispose(ansi_style_t *style);


code_t ansi_log_init(ansi_log_t *self, cli_writer_t *cli, bool auto_newline, bool auto_flush);
void ansi_log_reset(ansi_log_t *self);
code_t ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color);
code_t ansi_log_style_end(ansi_log_t *self);
code_t ansi_log_style_print(ansi_log_t *self, char *format, const char *mode, const char *fg_color, const char *bg_color, ...);
code_t ansi_log_style_printv(ansi_log_t *self, char *format, const char *mode, const char *fg_color, const char *bg_color, va_list valist);
code_t ansi_log_print(ansi_log_t *self, char *text);
code_t ansi_log_printf(ansi_log_t *self, char *format, ...);
code_t ansi_log_printv(ansi_log_t *self, char *format, va_list valist);
code_t ansi_log_putc(ansi_log_t *self, char c);
code_t ansi_log_put(ansi_log_t *self, void *c, len_t len);
code_t ansi_log_flush(ansi_log_t *self, bool add_newline);


void md_writer_init(md_writer_t *md, ansi_log_t *ansi, bool auto_newline, bool auto_flush);
void md_write(md_writer_t *md, char *format, ...);
void md_writev(md_writer_t *md, char *format, va_list valist);


code_t cli_writer_init(cli_writer_t *cli, stream_t *stream, cli_writer_config_t *args);
code_t cli_newline(cli_writer_t *cli, bool terminate);
code_t cli_heading(cli_writer_t *cli, cli_heading_t *heading, bool terminate, char *format, va_list valist);
code_t cli_write(cli_writer_t *cli, bool newline, bool terminate, char *format, ...);
code_t cli_writev(cli_writer_t *cli, bool newline, bool terminate, char *format, va_list valist);
code_t cli_put(cli_t *self, void *c, len_t len);
code_t cli_putc(cli_t *self, char c);
void cli_writer_dispose(cli_writer_t *self);
code_t cli_writer_create_log(cli_writer_t *self, icli_log_writer_t *log_writer, log_config_t *log_config);
code_t cli_reader_init(cli_reader_t *self, stream_t *input_stream, cli_reader_config_t *config);
code_t cli_reader_update(cli_reader_t *self);
/**
 * Hand the terminal to something else: from now on what is typed goes to @sink (echoed if
 * the cli echoes) and no commands are read. Ctrl-C is not passed on, it emits
 * `on_interrupt`. Bytes that do not fit in @sink are dropped.
 */
code_t cli_reader_redirect_input(cli_reader_t *self, stream_t *sink);
/**
 * Take the terminal back: commands are read again and the prompt is written.
 */
code_t cli_reader_release_input(cli_reader_t *self);
code_t cli_reader_parse_msg(cli_reader_t *self, char *cmd, cli_msg_t *out_cmd);
void cli_reader_dispose(cli_reader_t *self);

void cli_msg_dispose(cli_msg_t *cmd);

code_t cli_cmd_register(const cli_cmd_info_t *cmd_info);
// the registered command with that name, or NULL
const cli_cmd_info_t *cli_cmd_find(const char *name);
/**
 * Run a command line that is already split into its name and words, as if it had been
 * typed: finds the command, parses its arguments, invokes it, and reports failures on the
 * cli. The msg stays with the caller. Does not go through `dispatch`.
 * @return the result of the command, or why it did not run
 */
code_t cli_exec_msg(cli_t *cli, cli_msg_t *msg);
code_t cli_cmd_parse(cli_cmd_t *cmd, cli_msg_t *msg);
code_t cli_cmd_get_arg(cli_cmd_t *cmd, const char *long_name, const char *short_name, void **out_value);
code_t cli_cmd_get_str_opt(cli_cmd_t *cmd, const char *long_name, const char *short_name, char **out_value, char *def_value);
code_t cli_cmd_get_str_req(cli_cmd_t *cmd, const char *long_name, const char *short_name, char **out_value);
code_t cli_cmd_get_int8(cli_cmd_t *cmd, const char *long_name, const char *short_name, int8_t *out_value, int8_t def_value);
code_t cli_cmd_get_int16(cli_cmd_t *cmd, const char *long_name, const char *short_name, int16_t *out_value, int16_t def_value);
code_t cli_cmd_get_int32(cli_cmd_t *cmd, const char *long_name, const char *short_name, int32_t *out_value, int32_t def_value);
code_t cli_cmd_get_int64(cli_cmd_t *cmd, const char *long_name, const char *short_name, int64_t *out_value, int64_t def_value);
code_t cli_cmd_get_bool(cli_cmd_t *cmd, const char *long_name, const char *short_name, bool *out_value, bool def_value);
code_t cli_cmd_get_float(cli_cmd_t *cmd, const char *long_name, const char *short_name, float *out_value, float def_value);
void cli_cmd_dispose(cli_cmd_t *cmd);

/*
 * Output of a command and help. See docs/cli-commands.md.
 *
 * The cli is what the user of a command reads. The log (info(), error(), ...) is for
 * whoever debugs the system and can be on another port. A command writes its results and
 * its own failures to the cli with the calls below, and logs as usual on top of that.
 */
// Write to the output of a cli, without and with a newline.
code_t cli_print(cli_t *cli, const char *format, ...);
code_t cli_println(cli_t *cli, const char *format, ...);
/**
 * Write a line that nobody asked for at this moment (a background job ended, a device
 * connected). It goes on a line of its own, then the prompt and what was typed so far
 * are written again, so the user can carry on typing.
 */
code_t cli_notify(cli_t *cli, const char *format, ...);
// The same for the cli a command was typed on.
code_t cli_cmd_print(cli_cmd_t *cmd, const char *format, ...);
code_t cli_cmd_println(cli_cmd_t *cmd, const char *format, ...);
/*
 * Report that a command failed: prints `<command>: <message>` on the cli, logs the same
 * line as an error with @code, and returns @code so it can be returned directly:
 *     return cli_cmd_fail(self->cmd, CODE_NOT_FOUND, "%s: No such file or directory", path);
 * Write the message for the person at the terminal: what went wrong and, if there is
 * one, what to do about it. No function names, no codes.
 * A command that returns a failure without calling this gets a generic
 * `<command>: failed (CODE_...)` line from the reader.
 */
code_t cli_cmd_fail(cli_cmd_t *cmd, code_t code, const char *format, ...);
// `Usage: ...` line of a command.
void cli_cmd_print_usage(cli_t *cli, const cli_cmd_info_t *info);
// Usage, help text and the list of arguments and options of a command, built from its
// cli_cmd_info_t. This is what `help <command>` and `<command> --help` print.
void cli_cmd_print_help(cli_t *cli, const cli_cmd_info_t *info);
// The registered commands with their descriptions, sorted by name. `help` prints this.
void cli_print_cmds(cli_t *cli);


/*
 * A table of text cells for printing to a cli. See docs/cli-table.md.
 *
 * @text_len: bytes each cell can hold, including the terminator and any style escape
 *            sequences stored with the text.
 * @data: buffer of row_count * col_count * text_len bytes which must outlive the table,
 *            or NULL to allocate one (freed by cli_table_dispose).
 *
 * Every cell starts out empty. Row 0 is the header row.
 */
code_t cli_table_init(cli_table_t *self, cli_t *cli, slen_t row_count, slen_t col_count, len_t text_len, char *data);
// Sets the text of a cell. With a style, the style's escape sequence is stored before the
// text and its revert sequence after it. The style is copied and can be reused or changed
// afterwards. Text which doesn't fit is cut off at a character boundary.
code_t cli_table_write_cell(cli_table_t *self, slen_t row, slen_t col, const char *text, ansi_style_t *style);
// Sets a whole row from one string, with the cells separated by delimiter. Columns after
// the last field are cleared, fields after the last column are ignored.
code_t cli_table_row_parse(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *text);
code_t cli_table_row_parsef(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *format, ...);
code_t cli_table_row_parsev(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *format, va_list args);
code_t cli_table_write_row(cli_table_t *self, slen_t row, const char **text, ansi_style_t *style);
code_t cli_table_write_col(cli_table_t *self, slen_t col, const char **text, ansi_style_t *style);
// Prints the table. config can be NULL for the defaults (CLI_TABLE_PRINT_CONFIG()).
code_t cli_table_print(cli_table_t *self, cli_table_print_config_t *config);
code_t cli_table_dispose(cli_table_t *self);


code_t cli_init(cli_t *cli, cli_reader_t *reader, cli_writer_t *writer);
/*
 * Get the length in bytes of the next unit of text at @s: either one UTF-8 character or
 * one whole ANSI escape sequence. Returns 0 at the end of the string. A byte which is not
 * valid UTF-8 is returned as a unit of 1, so stepping by the result always moves forward.
 *
 * @out_visible: If non-NULL, set to true for a character (takes up one display column)
 *               and false for an escape sequence (takes up none).
 */
int cli_span_len(const char *s, bool *out_visible);
/*
 * Compute the display length (number if visible characters) of a UTF-8 string.
 * This function works similarly to utf8_display_length, but is provided for CLI-specific usage,
 * and will ignore any ANSI escape sequences or other non-visible or terminal related characters.
 *
 * @max_len: If positive, limits the number of bytes to consider from the string.
 *                If negative, limits the number of visible characters to count.
 *                If zero, the display length will expect a terminated string.
 * @out_bytes: If non-NULL, will be set to the number of bytes processed from the string.
 *
 * This function assumes input is valid UTF-8, optionally containing ANSI escape sequences.
 */
int cli_display_length(const char *s, int max_len, int *out_bytes);
/*
 * Extract a substring of a UTF-8 string, starting at the specified character index 
 * and spanning up to @max_chars visible characters, or until a null terminator is encountered.
 * This function works similarly to utf8_extract, but is provided for CLI-specific usage,
 * and leaves out any ANSI escape sequences, so @dst holds plain text only.
 *
 * @dst: The destination buffer where the extracted substring will be stored. 
 *            If NULL, the function will not write any output but will still 
 *            return the number of characters that would have been extracted.
 * @src: The source UTF-8 string from which to extract the substring.
 * @start: The starting character index within the source string from which to begin extraction.
 * @max_chars: If positive, the maximum number of visible characters to extract.
 *            If negative, the maximum number of bytes to extract.
 *            If zero, extract all characters until the null terminator.
 * 
 * Returns the number of visible characters extracted, or a negative value on error.
 *
 * This function assumes input is valid UTF-8.
 */
int cli_extract(char *dst, const char *src, int start, int max_chars);
void cli_dispose(cli_t *cli);



__decl_initializer__(cli);

#endif
