#ifdef T3_MOD_CORE_LOG

#include "t3/log.h"
#include <assert.h>
#include <stdarg.h>

#define DEF_WRITE_BUFFER_SIZE 256
log_writer_t def_log = { .assert_on_crit = true, .clock = NULL, .write_buffer = NULL };
char bin_buf[256];

static const char *LOG_TAG_DEBUG = "DEBUG";
static const char *LOG_TAG_INFO = "INFO";
static const char *LOG_TAG_WARN = "WARN";
static const char *LOG_TAG_ERROR = "ERROR";
static const char *LOG_TAG_FATAL = "FATAL";
static const char *LOG_TAG_UNKNOWN = "UNKNOWN";

void __validate_def_log() {
    if (def_log.write_buffer == NULL) {
        def_log.write_buffer = talloc(sizeof(char) * DEF_WRITE_BUFFER_SIZE);
        // raise_error_msg("no def_log, must call log_init before using logging calls");
    }
}

#ifdef HAL_CAPS_TIME
log_writer_t *log_init(bool assert_on_crit, stopwatch_t *clock, char *write_buffer) {
#else
log_writer_t *log_init(bool assert_on_crit, char *write_buffer) {
#endif
    log_writer_t *log = &def_log; // (log_writer_t*)talloc(sizeof(log_writer_t));

    // if (def_log == NULL) {
    //     def_log = log;
    // }

    log->assert_on_crit = assert_on_crit;
    log->write_buffer = write_buffer;
    if (log->write_buffer == NULL) {
        log->write_buffer = (char*)talloc(sizeof(char) * DEF_WRITE_BUFFER_SIZE);
    }

#ifdef HAL_CAPS_TIME
    log->clock = clock;
    if (log->clock == NULL) {
        log->clock = stopwatch_create(TIME_PREC_US, true);
    }
#endif

    return log;
}

void log_write(log_writer_t *log, log_severity_t severity, int code, const char *msg, va_list valist) {
    static int len;
    static const char *tag;
    // static time_base_t time;

    if (log == NULL) {
        log = &def_log;

        if (log->write_buffer == NULL) {
            log->write_buffer = (char*)talloc(sizeof(char) * DEF_WRITE_BUFFER_SIZE);
        }
    }

    len = vsprintf(log->write_buffer, msg, valist);
    log->write_buffer[len] = 0;

    if (severity == LOG_DEBUG) {
        tag = LOG_TAG_DEBUG;
    } else if (severity == LOG_INFO) {
        tag = LOG_TAG_INFO;
    } else if (severity == LOG_WARN) {
        tag = LOG_TAG_WARN;
    } else if (severity == LOG_ERROR) {
        tag = LOG_TAG_ERROR;
    } else if (severity == LOG_FATAL) {
        tag = LOG_TAG_FATAL;
    } else {
        tag = LOG_TAG_UNKNOWN;
    }

    // TODO: error codes, assertion/raise, timestamp?, etc...
    //time = stopwatch_convert_now(log->clock, TIME_PREC_S);
#ifdef HAL_CAPS_TIME
    if (log->clock != NULL) {
        printf("[%s](%i) %s\r\n", tag, log->clock->last_frame, log->write_buffer);
    } else
#endif
        printf("[%s] %s\r\n", tag, log->write_buffer);
    va_end(valist);
}

void log_debug(log_writer_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_DEBUG, 0, msg, valist);
}

void debug(const char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(&def_log, LOG_DEBUG, 0, msg, valist);
}

void log_info(log_writer_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_INFO, 0, msg, valist);
}

void info(const char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(&def_log, LOG_INFO, 0, msg, valist);
}

void log_warn(log_writer_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_WARN, 0, msg, valist);
}

void warn(const char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(&def_log, LOG_WARN, 0, msg, valist);
}

void log_error(log_writer_t *log, int code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_ERROR, code, msg, valist);
}

void error(int code, const char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(&def_log, LOG_ERROR, code, msg, valist);
}

void log_fatal(log_writer_t *log, int code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_FATAL, code, msg, valist);
}

void fatal(int code, const char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(&def_log, LOG_FATAL, code, msg, valist);
}

char *bin(int b, unsigned char bits) {
    char end = bits - 1;
    for (int i = end; i >= 0; i--) {
        bin_buf[end - i] = (b & (1 << i)) > 0 ? '1' : '0';
    }

    bin_buf[bits] = 0;

    return bin_buf;
}

char *bin8(char b) {
    return bin(b, 8);
}

#endif