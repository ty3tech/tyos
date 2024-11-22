#pragma once


#include "t3_common.h"
#include "t3/time.h"
// #include "t3/stream.h"


typedef struct __log_config {
    log_severity_t threshold;
    bool print_severity;
    bool print_tag;
    bool panic_on_fatal;
    char *tag;
    char *prefix;
    short indent;
    unsigned int log_counter;
    // struct __stream *stream;
#if HAL_CAPS(TIME)
    bool print_timestamp;
    stopwatch_t *clock;
#endif
// #if OS_CAPS(CORE_EVENTS)
//     event_t on_before_write;
//     event_t on_write;
// #endif
} log_config_t;


typedef struct {
    void *source;
    char *source_name;
    log_config_t config;
} component_log_t;


#if OS_CAPS(CORE_TIME)
#define LOG_CONFIG_CREATE_ARGS_DEF() {DEF_LOG_SEVERITY, true, true, true, NULL, NULL, 0, 0}
#else
#define LOG_CONFIG_CREATE_ARGS_DEF() {DEF_LOG_SEVERITY, true, true, true, NULL, NULL, 0, 0, false, NULL}
#endif


component_log_t *component_log_create(void *source, char *source_name, log_config_t *config);
void component_log_init(component_log_t *log, void *source, char *source_name, log_config_t *config);
void component_log_indent(component_log_t *log, short indent_by);
void component_log_indent_to(component_log_t *log, short indent_to);
void component_log_write(component_log_t *log, log_severity_t severity, code_t code, char *msg, va_list valist);
void component_header1(component_log_t *log, char *msg, ...);
void component_header2(component_log_t *log, char *msg, ...);
void component_header3(component_log_t *log, char *msg, ...);
void component_debug(component_log_t *log, char *msg, ...);
void component_verbose(component_log_t *log, char *msg, ...);
void component_info(component_log_t *log, char *msg, ...);
void component_warn(component_log_t *log, char *msg, ...);
code_t component_error(component_log_t *log, code_t code, char *msg, ...);
code_t component_fatal(component_log_t *log, code_t code, char *msg, ...);
void component_markdown(component_log_t *log, log_severity_t severity, code_t code, char *msg, ...);
