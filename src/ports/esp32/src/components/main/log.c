#include "t3/hal/log.h"
#include "t3/core/log.h"


#if OS_CAPS(CORE_LOG)

#include "esp_log.h"
#include "esp_private/log_lock.h"


static esp_log_level_t __get_esp_log_level(log_severity_t sev) {
    switch (sev) {
        case LOG_VERBOSE:
            return ESP_LOG_VERBOSE;
        case LOG_DEBUG:
            return ESP_LOG_DEBUG;
        case LOG_INFO:
        case LOG_NONE: // treat none as info since it comes from some non-logging source like a cli command
            return ESP_LOG_INFO;
        case LOG_WARN:
            return ESP_LOG_WARN;
        case LOG_ERROR:
        case LOG_FATAL:
            return ESP_LOG_ERROR;
        default:
            // shouldn't really log an error here?...
            return ESP_LOG_INFO;
    }
}

void hal_log_writer_init(ilog_writer_t *log) {
    // setup application level tracing if configured?

    // https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/app_trace.html#app-trace-logging-to-host
    // https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/app_trace.html#application-specific-tracing
    // esp_log_set_vprintf(esp_apptrace_vprintf);
}

// __initializer__(hal_logging,   
// )
void initialize_hal_logging() {
    // TODO: not sure this is needed? both hal_log_init and initialize_hal_logging?
    // maybe hal_log_init initializes a single writer if there are ever multiple?...
    // anything to do? 
    esp_log_level_set(log_get_severity_tag(LOG_NONE), __get_esp_log_level(LOG_NONE));
    esp_log_level_set(log_get_severity_tag(LOG_DEBUG), __get_esp_log_level(LOG_DEBUG));
    esp_log_level_set(log_get_severity_tag(LOG_VERBOSE), __get_esp_log_level(LOG_VERBOSE));
    esp_log_level_set(log_get_severity_tag(LOG_INFO), __get_esp_log_level(LOG_INFO));
    esp_log_level_set(log_get_severity_tag(LOG_WARN), __get_esp_log_level(LOG_WARN));
    esp_log_level_set(log_get_severity_tag(LOG_ERROR), __get_esp_log_level(LOG_ERROR));
    esp_log_level_set(log_get_severity_tag(LOG_FATAL), __get_esp_log_level(LOG_FATAL));
}

code_t hal_log_write(ilog_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {    
    // if (!esp_log_impl_lock_timeout()) {
    //     return CODE_LOCKED;
    // }

    if (valist_is_empty(valist)) {
        esp_log_write(
            __get_esp_log_level(severity), 
            log_get_severity_tag(severity),
            // (config != NULL && config->tag != NULL) ? config->tag : log_get_severity_tag(severity), 
            msg);
    } else {
        esp_log_writev(
            __get_esp_log_level(severity), 
            log_get_severity_tag(severity),
            // (config != NULL && config->tag != NULL) ? config->tag : log_get_severity_tag(severity), 
            msg, valist);
    }

    // esp_log_impl_unlock();

    return CODE_SUCCESS;
}


#endif