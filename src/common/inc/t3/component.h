#pragma once


#include "t3_common.h"
#include "t3/log.h"



#if OS_CAPS(CORE_LOG)



typedef struct {
    void *source;
    char *source_name;
    log_config_t config;
} component_log_t;

// to be used on a component that optionally accepts a component_log_t, or log_config_t, it it's config
#define COMPONENT_LOG_OPT \
    component_log_t *log;

// to be used on a component config that optionally accepts a component_log_t, or log_config_t
#define COMPONENT_LOG_OPT_CONFIG \
    component_log_t *log; \
    log_config_t *log_config; 

// to be used on the defaults of a component config that optionally accepts a component_log_t, or log_config_t
#define COMPONENT_LOG_OPT_CONFIG_DEFAULT \
    .log = NULL, \
    .log_config = NULL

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
void component_infov(component_log_t *log, char *msg, va_list valist);
void component_warn(component_log_t *log, char *msg, ...);
code_t component_error(component_log_t *log, code_t code, char *msg, ...);
code_t component_errorv(component_log_t *log, code_t code, char *msg, va_list valist);
code_t component_fatal(component_log_t *log, code_t code, char *msg, ...);
void component_markdown(component_log_t *log, log_severity_t severity, code_t code, char *msg, ...);

#else
#define COMPONENT_LOG_OPT 
#define COMPONENT_LOG_OPT_CONFIG
#define COMPONENT_LOG_OPT_CONFIG_DEFAULT 
#endif