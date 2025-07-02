#include "t3/component.h"
#include "t3/core/log.h"


#if OS_CAPS(CORE_LOG)

component_log_t *component_log_create(void *source, char *source_name, log_config_t *config) {
    component_log_t *log = mem->alloc0(sizeof(component_log_t));
    component_log_init(log, source, source_name, config);
    return log;
}

void component_log_init(component_log_t *log, void *source, char *source_name, log_config_t *config) {
    log->source = source;
    log->source_name = source_name;
    log->config = *config;
    log->config.prefix = source_name;
}

void component_log_indent(component_log_t *log, short indent_by) {
    if (log != NULL) {
        log_indent(&log->config, indent_by);
    }
}

void component_log_indent_to(component_log_t *log, short indent_to) {
    if (log != NULL) {
        log_indent_to(&log->config, indent_to);
    }
}

void component_log_write(component_log_t *log, log_severity_t severity, code_t code, char *msg, va_list valist) {
    if (log != NULL) {
        if (log->config.get_tag != NULL) {
            log->config.tag = log->config.get_tag(log->source);
        }
        log_writev(NULL, &log->config, severity, code, msg, valist);
    }
}

// TODO: customizable component header styles?
void component_header1(component_log_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading1(&log->config, msg, valist);
    va_end(valist);
}

void component_header2(component_log_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading2(&log->config, msg, valist);
    va_end(valist);
}

void component_header3(component_log_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading3(&log->config, msg, valist);
    va_end(valist);
}

void component_debug(component_log_t *log, char *msg, ...) {
    if (log != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_log_write(log, LOG_DEBUG, CODE_SUCCESS, msg, valist);
        va_end(valist);
    }
}

void component_verbose(component_log_t *log, char *msg, ...) {
    if (log != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_log_write(log, LOG_VERBOSE, CODE_SUCCESS, msg, valist);
        va_end(valist);    
    }
}

void component_infov(component_log_t *log, char *msg, va_list valist) {
    if (log != NULL) {
        component_log_write(log, LOG_INFO, CODE_SUCCESS, msg, valist);
    }
}

void component_info(component_log_t *log, char *msg, ...) {
    if (log != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_infov(log, msg, valist);
        va_end(valist);
    }
}

void component_warn(component_log_t *log, char *msg, ...) {
    if (log != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_log_write(log, LOG_WARN, CODE_SUCCESS, msg, valist);
        va_end(valist);
    }
}

code_t component_errorv(component_log_t *log, code_t code, char *msg, va_list valist) {
    if (log != NULL) {
        component_log_write(log, LOG_ERROR, code, msg, valist);
    }
    return code;
}

code_t component_error(component_log_t *log, code_t code, char *msg, ...) {
    if (log != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_errorv(log, code, msg, valist);
        va_end(valist);
    }
    return code;
}

code_t component_fatal(component_log_t *log, code_t code, char *msg, ...) {
    if (log != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_log_write(log, LOG_FATAL, code, msg, valist);
        va_end(valist);
    }
    return code;
}

#if OS_CAPS(CORE_MARKDOWN)
void component_markdown(component_log_t *log, log_severity_t severity, code_t code, char *msg, ...) {
    if (log != NULL) {
        va_list valist;
        va_start(valist, msg);
        log_markdownv(NULL, &log->config, severity, code, msg, valist);
        va_end(valist);
    }
}
#endif

#endif
