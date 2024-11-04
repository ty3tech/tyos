
#include "t3/log.h"
#include "t3/atomic.h"
#include <assert.h>
#include <stdarg.h>

#if OS_CAPS(CORE_LOG)


#define LOG_DEF_BUFFER_SIZE 512
#define DEF_LOG_SEVERITY LOG_DEBUG
#define LOG_INDENT_CHARS "    "
#define LOG_MAX_INDENT 24

const int INDENT_SIZE = sizeof(LOG_INDENT_CHARS) - 1;

// TODO: log_stream implementation to read/write log from streams

static bool __logging_initialized = false;
static char __def_log_buffer[LOG_DEF_BUFFER_SIZE];
log_writer_t def_log = { 
    .sev_thresh = DEF_LOG_SEVERITY, 
    .assert_on_crit = true, 
    .clock = NULL, 
    .write_buffer = __def_log_buffer,
    .log_timestamp = false,
    .indent = 0,
    .log_counter = 0,
#if OS_CAPS(CORE_EVENTS)
    .on_before_write = {},
    .on_write = {},
#endif
    .prefix = NULL
};

static char *LOG_TAG_DEBUG = "DEBUG";
static char *LOG_TAG_VERBOSE = "VERBOSE";
static char *LOG_TAG_INFO = "INFO";
static char *LOG_TAG_WARN = "WARN";
static char *LOG_TAG_ERROR = "ERROR";
static char *LOG_TAG_FATAL = "FATAL";
static char *LOG_TAG_UNKNOWN = "UNKNOWN";

log_writer_t *__validate_def_log() {
    if (def_log.write_buffer == NULL) {
        log_init(&def_log, true, NULL, NULL);
    }
    return &def_log;
}

const char *log_get_severity_tag(log_severity_t severity) {
    if (severity == LOG_DEBUG) {
        return LOG_TAG_DEBUG;
    } else if (severity == LOG_VERBOSE) {
        return LOG_TAG_VERBOSE;
    } else if (severity == LOG_INFO) {
        return LOG_TAG_INFO;
    } else if (severity == LOG_WARN) {
        return LOG_TAG_WARN;
    } else if (severity == LOG_ERROR) {
        return LOG_TAG_ERROR;
    } else if (severity >= LOG_FATAL) {
        return LOG_TAG_FATAL;
    } else {
        return LOG_TAG_UNKNOWN;
    }
}

#if HAL_CAPS(TIME)
log_writer_t *log_init(log_writer_t *log, bool assert_on_crit, stopwatch_t *clock, char *write_buffer) {
#else
log_writer_t *log_init(log_writer_t *log, bool assert_on_crit, char *write_buffer) {
#endif
    // log_writer_t *log = &def_log; // (log_writer_t*)talloc(sizeof(log_writer_t));

    // if (def_log == NULL) {
    //     def_log = log;
    // }

    log->sev_thresh = DEF_LOG_SEVERITY;
    log->assert_on_crit = assert_on_crit;
    log->write_buffer = write_buffer;
    log->log_timestamp = false;
    log->prefix = NULL;
    log->indent = 0;
    log->log_counter = 0;
#if OS_CAPS(CORE_EVENTS)
    event_init(&log->on_write);
    event_init(&log->on_before_write);
#endif
    if (log->write_buffer == NULL) {
        log->write_buffer = (char*)talloc(sizeof(char) * LOG_DEF_BUFFER_SIZE);
    }

#if HAL_CAPS(TIME)
    log->clock = clock;
    if (log->clock == NULL) {
        log->clock = stopwatch_create(TIME_PREC_US, true);
    }
#endif

    hal_log_init(log);

    __logging_initialized = true;

    return log;
}

WEAK code_t hal_log_write(log_writer_t *log, char *msg, log_severity_t sev) {
    printf(msg);
    return CODE_SUCCESS;
}

WEAK code_t hal_log_writef(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist) {
    code_t result = CODE_UNHANDLED;
    static int len;
    const char *tag = log->prefix;
    // static time_base_t time;

    if (msg == NULL) {
        msg = "(empty msg)";
    }

    int pbuf = 0;
    char buf[LOG_DEF_BUFFER_SIZE];

    for (int i = 0; i < log->indent; i++) {
        sprintf(buf + pbuf, LOG_INDENT_CHARS);
        pbuf += INDENT_SIZE;
    }

    if (tag == NULL) {
        tag = log_get_severity_tag(severity);
    }

    len_t tag_len = strnlen(tag, 16);
    sprintf(buf + pbuf, "[%s] ", tag);
    pbuf += tag_len + 3;
    // printf("[%s] %s\r\n", tag, log->write_buffer);
    
#if HAL_CAPS(TIME)
    // if (log->log_timestamp && log->clock != NULL) {
    //     printf("[%s](%i) %s\r\n", tag, log->clock->last_frame, log->write_buffer);
    // }
#endif

    len = vsprintf(buf + pbuf, msg, valist);
    pbuf += len;
    buf[pbuf++] = '\r';
    buf[pbuf++] = '\n';
    buf[pbuf] = 0;

    if (severity == LOG_FATAL) {
        // TODO: critical section
        hal_panic(buf);
    } else {
#if CAPS(CORE, ATOMIC)
        atomic_op_t *op = atomic_transient_begin();
        result = hal_log_write(log, buf, severity);
        // printf(buf);
        // printf("\r\n");
        if (op != NULL) {
            atomic_transient_end(op);
        }
#else
        result = hal_log_write(log, buf, severity);
#endif
    }

    return result;
}

void log_write(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist) {
    __initialize__(logging);
    if (log == NULL) {
        log = &def_log;
    }
    
    if (severity < log->sev_thresh) {
        return;
    }

    // TODO: make line breaks configurable?
    // TODO: use macros for log calls to allow including file and line number, optional line breaks, etc.
    // would eliminate the need for this buffer copying simply to add a line break char
    len_t len = strlcpy(__def_log_buffer, msg, sizeof(__def_log_buffer) - 1);
    __def_log_buffer[len] = '\n';
    __def_log_buffer[len + 1] = '\0';

    hal_log_writef(log, severity, code, __def_log_buffer, valist);

    va_end(valist);
}

void log_indent_to(log_writer_t *log, short indent_to) {
    if (indent_to < 0) {
        log->indent = 0;
    } else if (indent_to > LOG_MAX_INDENT) {
        log->indent = LOG_MAX_INDENT;
    } else {
        log->indent = indent_to;
    }
}

void log_indent(log_writer_t *log, short indent_by) {
    log_indent_to(log, log->indent + indent_by);
}

void indent(short indent_by) {
    log_indent(&def_log, indent_by);
}

void indent_to(short indent_to) {
    log_indent_to(&def_log, indent_to);
}

void log_debug(log_writer_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_DEBUG, 0, msg, valist);
}

void debug(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, LOG_DEBUG, 0, msg, valist);
}

void log_info(log_writer_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_INFO, 0, msg, valist);
}

void info(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, LOG_INFO, 0, msg, valist);
}

void log_warn(log_writer_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_WARN, 0, msg, valist);
}

void warn(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, LOG_WARN, 0, msg, valist);
}

code_t log_error(log_writer_t *log, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_ERROR, code, msg, valist);
    return code;
}

code_t error(code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, LOG_ERROR, code, msg, valist);
    return code;
}

code_t log_fatal(log_writer_t *log, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_FATAL, code, msg, valist);
    return code;
}

code_t fatal(code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, LOG_FATAL, code, msg, valist);
    return code;
}

char bin_buf[LOG_DEF_BUFFER_SIZE];



static void __bin_print_bit(bit_order_t bit_order, byte_t *bytes, uint8_t byte, uint8_t bit) {
    if (bit_order == BIT_ORDER_MSB) {
        bin_buf[(byte * 9) + bit] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
    } else {
        bin_buf[(byte * 9) + (7 - bit)] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
    }
}

static void __bin_print_byte(bit_order_t bit_order, divmodu32_result_t divmod, byte_t *bytes, uint8_t byte, uint8_t bit) {
    for (int bit = 0; bit < (byte == divmod.quotient ? (7 - divmod.remainder) : 8); bit++) {
        __bin_print_bit(bit_order, bytes, byte, bit);
    }
    bytes += 1;
    if (byte < divmod.quotient - 1) {
        bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
    }
}

char *bin(void *b, uint16_t bits, byte_order_t byte_order, bit_order_t bit_order) {
    // TODO: add byte_order option? 
    // TODO: add spacing/format option?
    if (bits > LOG_DEF_BUFFER_SIZE) {
        error(CODE_TRUNCATED, "bin buffer size %i is less than requested bits %i. result will be truncated.", LOG_DEF_BUFFER_SIZE, bits);
        bits = LOG_DEF_BUFFER_SIZE;
    } else if (bits == 0) {
        error(CODE_INVALID_ARGS, "requested bits is 0, no bits to convert");
        return NULL;
    }

    byte_t *bytes = (byte_t*)b;
        divmodu32_result_t divmod = divmodu32(bits, 8);

    if (byte_order == CFG_SYS_BYTE_ORDER) {
        for (int byte = 0; byte < divmod.quotient; byte++) {
            __bin_print_byte(bit_order, divmod, bytes, byte, 0);
            // for (int bit = 0; bit < (byte == divmod.quotient ? (7 - divmod.remainder) : 8); bit++) {
            //     __bin_print_bit(bit_order, bytes, byte, bit);
            // }
            // bytes += 1;
            // if (byte < divmod.quotient - 1) {
            //     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
            // }
            bytes += 1;
        }
    } else {
        // need to reverse the byte order on the output
        for (int byte = divmod.quotient - 1; byte >= 0; byte--) {
            __bin_print_byte(bit_order, divmod, bytes, byte, 0);
            // for (int bit = 0; bit < (byte == divmod.quotient ? (7 - divmod.remainder) : 8); bit++) {
            //     __bin_print_bit(bit_order, bytes, byte, bit);
            // }
            // bytes += 1;
            // if (byte < divmod.quotient - 1) {
            //     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
            // }
            bytes += 1;
        }
    } 

    bin_buf[((bits / 8) * 9) - 1] = 0;

    return bin_buf;
}




// char *bin(void *b, unsigned char bits, byte_order_t byte_order, bit_order_t bit_order) {
//     // TODO: add byte_order option? 
//     // TODO: add spacing/format option?
//     if (bits > LOG_DEF_BUFFER_SIZE) {
//         error(CODE_TRUNCATED, "bin buffer size %i is less than requested bits %i. result will be truncated.", LOG_DEF_BUFFER_SIZE, bits);
//         bits = LOG_DEF_BUFFER_SIZE;
//     } else if (bits == 0) {
//         error(CODE_INVALID_ARGS, "requested bits is 0, no bits to convert");
//         return NULL;
//     }

//     byte_t *bytes = (byte_t*)b;
//         divmodu32_result_t divmod = divmodu32(bits, 8);

//     if (byte_order == BYTE_ORDER_LSB) {
//         if (bit_order == BIT_ORDER_MSB) {
//             for (int byte = 0; byte < divmod.quotient; byte++) {
//                 for (int bit = 0; bit < (byte == divmod.quotient ? (7 - divmod.remainder) : 8); bit++) {
//                     bin_buf[(byte * 9) + bit] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
//                 }
//                 bytes += 1;
//                 if (byte < divmod.quotient - 1) {
//                     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
//                 }
//             }
//         } else if (bit_order == BIT_ORDER_LSB) {
//             for (int byte = 0; byte < divmod.quotient; byte++) {
//                 for (int bit = (byte == divmod.quotient ? (7 - divmod.remainder) : 7); bit >= 0; bit--) {
//                     bin_buf[(byte * 9) + (7 - bit)] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
//                 }
//                 bytes += 1;
//                 if (byte < divmod.quotient - 1) {
//                     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
//                 }
//             }
//         }
//     } else if (byte_order == BYTE_ORDER_MSB) {
//         if (bit_order == BIT_ORDER_MSB) {
//             for (int byte = divmod.quotient - 1; byte >= 0; byte--) {
//                 for (int bit = 0; bit < (byte == divmod.quotient ? (7 - divmod.remainder) : 8); bit++) {
//                     bin_buf[(byte * 9) + bit] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
//                 }
//                 bytes += 1;
//                 if (byte < divmod.quotient - 1) {
//                     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
//                 }
//             }
//         } else if (bit_order == BIT_ORDER_LSB) {
//             for (int byte = divmod.quotient - 1; byte >= 0; byte--) {
//                 for (int bit = (byte == divmod.quotient ? (7 - divmod.remainder) : 7); bit >= 0; bit--) {
//                     bin_buf[(byte * 9) + (7 - bit)] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
//                 }
//                 bytes += 1;
//                 if (byte < divmod.quotient - 1) {
//                     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
//                 }
//             }
//         }
//     } else {
//         error(CODE_INVALID_ARGS, "invalid byte order %i", byte_order);
//         return NULL;
//     }

//     bin_buf[((bits / 8) * 9) - 1] = 0;

//     return bin_buf;
// }

char *bin8(char b) {
    return bin(&b, 8, BYTE_ORDER_MSB, BIT_ORDER_LSB);
}

#endif