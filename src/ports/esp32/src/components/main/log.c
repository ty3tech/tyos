#include "t3/hal/log.h"
#include "t3/log.h"
#include "esp_log.h"
#include "esp_app_trace.h"


static esp_log_level_t __get_esp_log_level(log_severity_t sev) {
    switch (sev) {
        case LOG_DEBUG:
        case LOG_VERBOSE:
            return ESP_LOG_VERBOSE;
        case LOG_INFO:
            return ESP_LOG_DEBUG;
        case LOG_WARN:
            return ESP_LOG_INFO;
        case LOG_ERROR:
            return ESP_LOG_WARN;
        case LOG_FATAL:
            return ESP_LOG_ERROR;
        default:
            // shouldn't really log an error here?...
            return ESP_LOG_INFO;
    }
}

static void __esp_log_level_set(log_severity_t sev) {
    esp_log_level_set(log_get_severity_tag(sev), __get_esp_log_level(sev));
}

void hal_log_writer_init(log_writer_t *log) {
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
    esp_log_level_set(log_get_severity_tag(LOG_DEBUG), __get_esp_log_level(LOG_DEBUG));
    esp_log_level_set(log_get_severity_tag(LOG_VERBOSE), __get_esp_log_level(LOG_VERBOSE));
    esp_log_level_set(log_get_severity_tag(LOG_INFO), __get_esp_log_level(LOG_INFO));
    esp_log_level_set(log_get_severity_tag(LOG_WARN), __get_esp_log_level(LOG_WARN));
    esp_log_level_set(log_get_severity_tag(LOG_ERROR), __get_esp_log_level(LOG_ERROR));
    esp_log_level_set(log_get_severity_tag(LOG_FATAL), __get_esp_log_level(LOG_FATAL));
}

code_t hal_log_writef(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist) {
    esp_log_writev(
        __get_esp_log_level(severity), 
        log->prefix != 
        NULL ? log->prefix : log_get_severity_tag(severity), 
        msg, valist);

    return CODE_SUCCESS;
}

code_t hal_log_write(log_writer_t *log, char *msg, log_severity_t severity) {
    esp_log_write(
        __get_esp_log_level(severity), 
        log->prefix != NULL ? log->prefix : log_get_severity_tag(severity), 
        msg);

    return CODE_SUCCESS;
}