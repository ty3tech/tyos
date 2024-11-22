#pragma once


#include "t3/core.h"
#include "t3/log.h"
#include "t3/hal/log.h"
#include "t3/hal/stream.h"
#include "t3/core/events.h"
#include "t3/containers/stack.h"
#include "t3/hal/io.h"


#if OS_CAPS(CORE_LOG)

#if OS_CAPS(CORE_TIME)
#include "t3/core/time.h"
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



__decl_initializer__(logging);
__decl_initializer__(hal_logging);

#define DEF_LOG_SEVERITY LOG_DEBUG
#define BIN_DEF_SPACE_CHAR '|'

extern log_writer_t def_log;

typedef struct {
    const char *mode;
    const char *fg_color;
    const char *bg_color;
    char buf[64];
} ansi_style_t;

typedef struct {
    log_writer_t *log;
    ansi_style_t def_style;
    ansi_style_t styles[4];
    stack_t style_stack;
    bool auto_flush;
    bool auto_newline;
    log_severity_t severity;
    code_t code;
} ansi_log_t;

// typedef struct {
//     log_severity_t severity;
//     code_t code;
//     char *msg;
//     va_list valist;
// } log_entry_t;

// TODO: logging facade modules can use to customize logging calls
// typedef struct {
//     char *prefix;
//     void *source;
//     char *source_name;
// } component_log_t;


// TODO: customizable header styles?
extern char log_header1_open[];
extern char log_header1_close[];
extern char log_header2_open[];
extern char *log_header2_close;
extern char log_header3_open[];
extern char *log_header3_close;

extern const va_list valist_empty;
#define valist_is_empty(_valist) (_valist.__va_ndx == 0 && _valist.__va_stk == NULL && _valist.__va_reg == NULL)


typedef struct {
    log_severity_t threshold;
    bool print_severity;
    bool print_tag;
    bool print_source;
    bool panic_on_fatal;
    void *source;
    char *source_name;
    char *prefix;
    char *tag;
    stream_t *stream;
    bool use_shared_buffer;
#if OS_CAPS(CORE_TIME)
    bool print_timestamp;
    stopwatch_t *clock;
#endif
} log_writer_create_args_t;

#if OS_CAPS(CORE_TIME)
#define LOG_WRITER_CREATE_ARGS_DEF() {DEF_LOG_SEVERITY, true, true, true, true, NULL, NULL, NULL, NULL, NULL, false}
#else
#define LOG_WRITER_CREATE_ARGS_DEF() {DEF_LOG_SEVERITY, true, true, true, true, NULL, NULL, NULL, NULL, NULL, false, false, NULL}
#endif




void ansi_style_init(ansi_style_t *style);
void ansi_style_set(ansi_style_t *style, const char *mode, const char *fg_color, const char *bg_color);
void ansi_style_reset(ansi_style_t *style);

void ansi_log_init(ansi_log_t *self, log_writer_t *log, bool auto_flush, bool auto_newline, log_severity_t severity, code_t code);
void ansi_log_reset(ansi_log_t *self);
void ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color);
void ansi_log_style_end(ansi_log_t *self);
// void ansi_log_style_print(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color);
void ansi_log_style_print(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, ...);
void ansi_log_style_printv(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, va_list valist);
void ansi_log_print(ansi_log_t *self, char *text);
void ansi_log_printf(ansi_log_t *self, char *text, ...);
void ansi_log_printv(ansi_log_t *self, char *text, va_list valist);
code_t ansi_log_flush(ansi_log_t *self, bool add_newline);


log_writer_t *log_writer_init(log_writer_t *log, log_writer_create_args_t *args);
code_t log_writer_flush(log_writer_t *self, log_severity_t severity, code_t code);
// #if OS_CAPS(CORE_TIME)
// log_writer_t *log_writer_init(log_writer_t *log, bool panic_on_fatal, stopwatch_t *clock, char *write_buffer);
// #else
// log_writer_t *log_writer_init(log_writer_t *log, bool panic_on_fatal, char *write_buffer);
// #endif
const char *log_get_severity_tag(log_severity_t severity);
void log_indent(log_config_t *config, short indent_by);
void log_indent_to(log_config_t *config, short indent_to);
void indent(short indent_by);
void indent_to(short indent_to);
void log_write(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist);
void log_header(log_config_t *config, char *msg, char *open, char *close, va_list valist);
void header1(char *msg, ...);
void log_header1(log_config_t *config, char *msg, ...);
void header2(char *msg, ...);
void log_header2(log_config_t *config, char *msg, ...);
void header3(char *msg, ...);
void log_header3(log_config_t *config, char *msg, ...);
void log_debug(log_config_t *config, char *msg, ...);
void log_verbose(log_config_t *log, char *msg, ...);
void verbose(char *msg, ...);
void log_info(log_config_t *config, char *msg, ...);
void log_warn(log_config_t *config, char *msg, ...);
code_t log_error(log_config_t *config, code_t code, char *msg, ...);
code_t log_fatal(log_config_t *config, code_t code, char *msg, ...);

void log_markdown(log_writer_t *log, log_severity_t severity, code_t code, char *msg, ...);
void log_markdownv(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist);


char *bin(void *b, uint16_t bits, byte_order_t byte_order, bit_order_t bit_order);
char *bin8(char b);

#endif