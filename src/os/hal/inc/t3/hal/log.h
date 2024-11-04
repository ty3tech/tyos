#pragma once


#include "t3/hal/core.h"
#include "t3/hal/time.h"
#include "t3/events.h"


#if OS_CAPS(CORE_LOG)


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
    log_severity_t sev_thresh;
    bool assert_on_crit;
    bool log_timestamp;
#if HAL_CAPS(TIME)
    stopwatch_t *clock;
#endif
    char *write_buffer;
    char *prefix;
    short indent;
    unsigned int log_counter;
#if OS_CAPS(CORE_EVENTS)
    event_t on_before_write;
    event_t on_write;
#endif
} log_writer_t;




extern void hal_log_init(log_writer_t *log);
extern code_t hal_log_write(log_writer_t *log, char *msg, log_severity_t sev);
extern code_t hal_log_writef(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist);


#endif