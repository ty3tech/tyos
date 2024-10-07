#include "t3/hal/log.h"
// #include "esp_log.h"


void hal_log_init(log_writer_t *log);

code_t hal_log_write(log_writer_t *log, char *msg, log_severity_t sev);