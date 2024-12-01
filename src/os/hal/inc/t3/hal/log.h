#pragma once


#include "t3/hal/core.h"
#include "t3/core/log.h"


#if OS_CAPS(CORE_LOG)


extern void hal_log_writer_init(ilog_writer_t *log);
extern code_t hal_log_write(ilog_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist);
extern code_t hal_log_stream(ilog_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, stream_t *stream, va_list valist);


#endif