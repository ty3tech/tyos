#include "t3/hal/log.h"
#include "esp_log.h"


static esp_log_level_t __get_esp_log_level(log_severity_t sev) {
    switch (sev) {
        case LOG_DEBUG:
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

void hal_log_init(log_writer_t *log) {
    // anything to do?
}

// __initializer__(hal_logging,   
// )
void initialize_hal_logging() {
    // TODO: not sure this is needed? both hal_log_init and initialize_hal_logging?
    // maybe hal_log_init initializes a single writer if there are ever multiple?...
    // anything to do? 
}

code_t hal_log_write(log_writer_t *log, char *msg, log_severity_t sev) {
    printf(msg);

    // esp_log_level_t level = __get_esp_log_level(sev);

    // esp_log_write(level, log->prefix, msg, "");

    return CODE_SUCCESS;
}