#pragma once


#include "t3/hal/core.h"
#include "t3/core/log.h"


#if OS_CAPS(CORE_LOG)


extern void hal_log_writer_init(log_writer_t *log);
extern code_t hal_log_write(log_writer_t *log, log_config_t *config, char *msg, log_severity_t sev);
extern code_t hal_log_writef(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist);


#endif