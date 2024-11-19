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
    stream_t *stream;
    log_writer_t *log;
    ansi_style_t def_style;
    ansi_style_t styles[4];
    stack_t style_stack;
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

void ansi_log_init(ansi_log_t *self, log_writer_t *log);
void ansi_log_reset(ansi_log_t *self);
void ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color);
void ansi_log_style_end(ansi_log_t *self);
void ansi_log_style_text(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color);
void ansi_log_write(ansi_log_t *self, char *text);
void ansi_log_writef(ansi_log_t *self, char *text, ...);
void ansi_log_vwrite(ansi_log_t *self, char *text, va_list valist);


log_writer_t *log_writer_init(log_writer_t *log, log_writer_create_args_t *args);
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

char *bin(void *b, uint16_t bits, byte_order_t byte_order, bit_order_t bit_order);
char *bin8(char b);

#endif