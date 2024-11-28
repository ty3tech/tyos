#pragma once

#include "t3_common.h"
// #include "t3/events.h"
#include "t3/stream.h"
#include "t3/component.h"
// #include "t3/time.h"
#include <stdarg.h>


#if OS_CAPS(CORE_LOG)


typedef struct __log_writer_state log_writer_state_t;

typedef struct __log_writer log_writer_t;
typedef struct __log_config log_config_t;

typedef struct __log_writer {
//     log_severity_t threshold;
//     bool panic_on_fatal;
// #if HAL_CAPS(TIME)
//     bool print_timestamp;
//     stopwatch_t *clock;
// #endif
//     bool print_severity;
//     bool print_tag;
//     bool print_source;
//     char *tag;
//     char *prefix;
//     void *source;
//     char *source_name;
//     short indent;
//     unsigned int log_counter;
    stream_t *stream;
    cli_writer_t *cli;
    // ansi_log_t ansi;
    log_config_t *config;
    log_writer_state_t *state;
// #if OS_CAPS(CORE_EVENTS)
//     event_t on_before_write;
//     event_t on_write;
// #endif
} log_writer_t;

// TODO: different types of log_writer's? (e.g. cli, file, stream, etc.)

#endif


