#pragma once


#include "t3/hal/core.h"
#include "t3/hal/time.h"
#include "t3/hal/stream.h"
#include "t3/events.h"
#include "t3/containers/stack.h"


#if OS_CAPS(CORE_LOG)

typedef struct __log_writer log_writer_t;

typedef enum {
    LOG_DEBUG = 0,
    LOG_VERBOSE = 1,
    LOG_INFO = 2,
    LOG_WARN = 3,
    LOG_ERROR = 4,
    LOG_FATAL = 5,
    LOG_MAX = 6
} log_severity_t;

typedef struct {
    const char *mode;
    const char *fg_color;
    const char *bg_color;
    char buf[16];
} ansi_style_t;

typedef struct {
    stream_t *log_stream;
    log_writer_t *log;
    char style_buf[16];
    ansi_style_t def_style;
    ansi_style_t styles[4];
    stack_t style_stack;
} ansi_log_t;

typedef struct __log_writer {
    log_severity_t threshold;
    bool assert_on_crit;
#if HAL_CAPS(TIME)
    bool print_timestamp;
    stopwatch_t *clock;
#endif
    bool print_severity;
    bool print_tag;
    bool print_source;
    char *tag;
    char *prefix;
    void *source;
    char *source_name;
    short indent;
    unsigned int log_counter;
    stream_t *log_stream;
    ansi_log_t ansi;
#if OS_CAPS(CORE_EVENTS)
    event_t on_before_write;
    event_t on_write;
#endif
} log_writer_t;




extern void hal_log_writer_init(log_writer_t *log);
extern code_t hal_log_write(log_writer_t *log, char *msg, log_severity_t sev);
extern code_t hal_log_writef(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist);


#endif