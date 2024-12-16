#pragma once


#include "t3_common.h"
#include "t3/time.h"

typedef struct __log_config log_config_t;

typedef str_t(*log_entry_formatter)(log_config_t *config, log_severity_t severity, code_t code);
typedef char *(*log_tagger_t)(void *source);

typedef struct __log_config {
    log_severity_t threshold;
    bool print_severity;
    bool print_tag;
    bool panic_on_fatal;
    char *tag;
    // TODO: this is awkward because it's really expecting the source of a component_log,
    // but it's not clear how to make that work from here without a circular dependency
    // since this will end up being called by the log_writer, not the component_log
    // and the log_writer doesn't know anything about the component_log
    log_tagger_t get_tag; 
    char *prefix;
    short indent;
    unsigned int log_counter;
    log_entry_formatter format_entry_prefix;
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
#define LOG_CONFIG_CREATE_ARGS_DEF(...) {LOG_VERBOSE, true, true, true, NULL, NULL, NULL, 0, 0, NULL, __VA_ARGS__ }
#else
#define LOG_CONFIG_CREATE_ARGS_DEF() {LOG_VERBOSE, true, true, true, NULL, NULL, NULL, 0, 0, NULL, false, NULL}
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
