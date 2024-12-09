#pragma once

#include "t3_common.h"
// #include "t3/events.h"
#include "t3/stream.h"
#include "t3/component.h"
// #include "t3/time.h"
#include <stdarg.h>



// TODO: need to unfuck this dependency mess between logging and components...
// logging shouldn't depend on components or much else, but still needs to
// be able to reference things like stream which then can't directly reference logging
// so there needs to be a way to break this circular dependency
// for example, log_config lives in components, but log_writer lives in logging
// and log_config can't know anything about log_writer which can be problematic

#if OS_CAPS(CORE_LOG)


typedef struct __log_writer_state log_writer_state_t;

// typedef struct __log_writer log_writer_t;
typedef struct __log_config log_config_t;

typedef enum {
    LOG_WRITER_TYPE_UNKNOWN,
    LOG_WRITER_TYPE_BUF,
    LOG_WRITER_TYPE_STREAM,
    LOG_WRITER_TYPE_CLI,
    LOG_WRITER_TYPE_CUSTOM,
} log_writer_type_t;

// typedef struct __log_writer {
//     stream_t *stream;
//     cli_writer_t *cli;
//     log_config_t *config;
//     log_writer_state_t *state;
// } log_writer_t;

typedef struct __ilog_writer {
    log_config_t config;
    log_writer_type_t type;
    impl_t impl;
    log_writer_state_t *state;
    void(*write)(struct __ilog_writer *self, log_config_t *config, log_severity_t severity, code_t code, char *msg, ...);
    void(*writev)(struct __ilog_writer *self, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist);
    code_t(*flush)(struct __ilog_writer *self);
} ilog_writer_t;

typedef struct {
    ilog_writer_t base;
    ibuf_t *buf;
} ibuf_log_writer_t;

typedef struct {
    ilog_writer_t base;
    stream_t *stream;
} istream_log_writer_t;

typedef struct {
    istream_log_writer_t base;
    cli_writer_t *cli;
} icli_log_writer_t;

// TODO: different types of log_writer's? (e.g. cli, file, stream, etc.)

#endif


