#ifdef T3_MOD_CORE_LOG

#pragma once

#include "t3/core.h"
#ifdef HAL_CAPS_TIME
#include "t3/time.h"
#endif


typedef enum {
    LOG_DEBUG = 0,
    LOG_INFO = 1,
    LOG_WARN = 2,
    LOG_ERROR = 3,
    LOG_FATAL = 4
} log_severity_t;

typedef struct {
    log_severity_t sev_thresh;
    bool assert_on_crit;
    bool log_timestamp;
#ifdef HAL_CAPS_TIME
    stopwatch_t *clock;
#endif
    char *write_buffer;
} log_writer_t;

extern log_writer_t def_log;

#ifdef HAL_CAPS_TIME
log_writer_t *log_init(bool assert_on_crit, stopwatch_t *clock, char *write_buffer);
#else
log_writer_t *log_init(bool assert_on_crit, char *write_buffer);
#endif
void log_write(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist);
void log_debug(log_writer_t *log, char *msg, ...);
void debug(char *msg, ...);
void log_info(log_writer_t *log, char *msg, ...);
void info(char *msg, ...);
void log_warn(log_writer_t *log, char *msg, ...);
void warn(char *msg, ...);
code_t log_error(log_writer_t *log, code_t code, char *msg, ...);
code_t error(code_t code, char *msg, ...);
code_t log_fatal(log_writer_t *log, code_t code, char *msg, ...);
code_t fatal(code_t code, char *msg, ...);

char *bin(int b, unsigned char bits);
char *bin8(char b);

#endif