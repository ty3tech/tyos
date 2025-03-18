#pragma once


#include "t3_common.h"
#include "t3/core.h"
#include "t3/core/bin.h"
#include "t3/core/stream.h"
#include "t3/containers/stack.h"



extern const va_list valist_empty;

/* the ESP32 implementation of va_list includes some hidden fields we can use to determine of a va_list is empty 
    need to find the equivalent for other platforms */
#ifdef __ESP32__
#define VALIST_IS_EMPTY(_valist) (_valist.__va_ndx == 0 && _valist.__va_stk == NULL && _valist.__va_reg == NULL)
#endif
#ifdef __RP2__
/* TODO: find a solution to this that works cross-platform 
    one idea is to wrap the va calls in a custom struct that can determine 
    it's own empty state, kind of described in this article:
    https://stackoverflow.com/questions/11695237/creating-va-list-dynamically-in-gcc-can-it-be-done */
#define VALIST_IS_EMPTY(_valist) (_valist.__ap == NULL)
// #define VALIST_IS_EMPTY(_valist) (false)
#endif

/******** ANSI *********/
// https://gist.github.com/fnky/458719343aabd01cfb17a3a4f7296797

#define ANSI_ESCAPE "\033"
#define ANSI_CSI "[" 
#define ANSI_DCS "P"
#define ANSI_OSC "]"
#define ANSI_SEP ";"
#define ANSI_RESET "0"

#define ANSI_GRAPHICS_BEGIN ANSI_ESCAPE ANSI_CSI
#define ANSI_GRAPHICS_END "m"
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


#define CLI_READER_BUF_SIZE 32


struct __cli_writer;


typedef struct {
    const char *mode;
    const char *fg_color;
    const char *bg_color;
    char buf[64];
} ansi_style_t;

typedef struct {
    stream_t *stream;
    struct __cli_writer *cli;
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
    stream_t *stream;
    uint16_t width;
    ansi_log_t ansi;
    md_writer_t md;
    bool auto_terminate;
    bool auto_newline;
    void(*write)(struct __cli_writer *self, char *format, ...);
} cli_writer_t;

typedef struct {
    uint16_t width;
    bool auto_terminate;
    bool auto_newline;
    bool auto_flush;
} cli_writer_init_args_t;
#define CLI_WRITER_INIT_ARGS() ((cli_writer_init_args_t){ 128, true, true, true })

typedef struct {
    char *name;
    char **args;
    mlen_t arg_count;
} cli_cmd_t;

typedef struct {
    stream_t *stream;
    event_t on_receive;
    event_t on_cmd;
    char buffer[CLI_READER_BUF_SIZE];
    blob_t buf;
    bin_reader_t reader;
    bin_writer_t writer;
    bool auto_newline;
    bool auto_terminate;
    bool auto_parse_cmds;
} cli_reader_t;


extern cli_heading_t cli_heading1;
extern cli_heading_t cli_heading2;
extern cli_heading_t cli_heading3;


ansi_style_t *ansi_style_take();
void ansi_style_init(ansi_style_t *style);
void ansi_style_set(ansi_style_t *style, const char *mode, const char *fg_color, const char *bg_color);
char *ansi_style_revert(ansi_style_t *style, ansi_style_t *revert_to);
char *ansi_style_revert_mode(ansi_style_t *style);
void ansi_style_reset(ansi_style_t *style);
void ansi_style_dispose(ansi_style_t *style);


void ansi_log_init(ansi_log_t *self, cli_writer_t *cli, bool auto_newline, bool auto_flush);
void ansi_log_reset(ansi_log_t *self);
void ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color);
void ansi_log_style_end(ansi_log_t *self);
void ansi_log_style_print(ansi_log_t *self, char *format, const char *mode, const char *fg_color, const char *bg_color, ...);
void ansi_log_style_printv(ansi_log_t *self, char *format, const char *mode, const char *fg_color, const char *bg_color, va_list valist);
void ansi_log_print(ansi_log_t *self, char *text);
void ansi_log_printf(ansi_log_t *self, char *format, ...);
void ansi_log_printv(ansi_log_t *self, char *format, va_list valist);
code_t ansi_log_flush(ansi_log_t *self, bool add_newline);


void md_writer_init(md_writer_t *md, ansi_log_t *ansi, bool auto_newline, bool auto_flush);
void md_write(md_writer_t *md, char *format, ...);
void md_writev(md_writer_t *md, char *format, va_list valist);


void cli_writer_init(cli_writer_t *cli, stream_t *stream, cli_writer_init_args_t *args);
void cli_newline(cli_writer_t *cli, bool terminate);
void cli_heading(cli_writer_t *cli, cli_heading_t *heading, bool terminate, char *format, va_list valist);
void cli_putc(ansi_log_t *self, char c);
void cli_put(ansi_log_t *self, void *c, len_t len);
void cli_write(cli_writer_t *cli, bool newline, bool terminate, char *format, ...);
void cli_writev(cli_writer_t *cli, bool newline, bool terminate, char *format, va_list valist);

code_t cli_reader_init(cli_reader_t *self, stream_t *input_stream);
code_t cli_reader_parse_cmd(cli_reader_t *self, char *cmd, cli_cmd_t *out_cmd);

__decl_initializer__(cli);
