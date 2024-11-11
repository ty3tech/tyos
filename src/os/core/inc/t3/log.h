#pragma once


#include "t3/hal/log.h"
#include "t3/core.h"
#include "t3/events.h"
#include "t3/hal/io.h"


#if OS_CAPS(CORE_LOG)

#if OS_CAPS(CORE_TIME)
#include "t3/time.h"
#endif


#define BIN_DEF_SPACE_CHAR '|'

extern log_writer_t def_log;

// TODO: logging facade modules can use to customize logging calls
// typedef struct {
//     char *prefix;
//     void *source;
// } component_log_t;



#if OS_CAPS(CORE_TIME)
log_writer_t *log_init(log_writer_t *log, bool assert_on_crit, stopwatch_t *clock, char *write_buffer);
#else
log_writer_t *log_init(log_writer_t *log, bool assert_on_crit, char *write_buffer);
#endif
const char *log_get_severity_tag(log_severity_t severity);
void log_indent(log_writer_t *log, short indent_by);
void log_indent_to(log_writer_t *log, short indent_to);
void indent(short indent_by);
void indent_to(short indent_to);
void log_write(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist);
void log_debug(log_writer_t *log, char *msg, ...);
void debug(char *msg, ...);
// void log_verbose(log_writer_t *log, char *msg, ...);
// void verbose(char *msg, ...);
void log_info(log_writer_t *log, char *msg, ...);
void info(char *msg, ...);
void log_warn(log_writer_t *log, char *msg, ...);
void warn(char *msg, ...);
code_t log_error(log_writer_t *log, code_t code, char *msg, ...);
code_t error(code_t code, char *msg, ...);
code_t log_fatal(log_writer_t *log, code_t code, char *msg, ...);
code_t fatal(code_t code, char *msg, ...);

char *bin(void *b, uint16_t bits, byte_order_t byte_order, bit_order_t bit_order);
char *bin8(char b);

#endif