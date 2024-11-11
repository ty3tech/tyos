
#include "t3/log.h"
#include "t3/atomic.h"
#include <assert.h>
#include <stdarg.h>

#if OS_CAPS(CORE_LOG)


static char *LOG_TAG_DEBUG = "[DEBUG]";
static char *LOG_TAG_VERBOSE = "[VERBOSE]";
static char *LOG_TAG_INFO = "[INFO]";
static char *LOG_TAG_WARN = "[WARN]";
static char *LOG_TAG_ERROR = "[ERROR]";
static char *LOG_TAG_FATAL = "[FATAL]";
static char *LOG_TAG_UNKNOWN = "[UNKNOWN]";



// https://gist.github.com/fnky/458719343aabd01cfb17a3a4f7296797

#define ANSI_ESCAPE "\033"
#define ANSI_CSI "[" 
#define ANSI_DCS "P"
#define ANSI_OSC "]"
#define ANSI_SEP ";"
#define ANSI_RESET "0"

#define ANSI_GRAPHICS_BEGIN ANSI_ESCAPE ANSI_CSI
#define ANSI_GRAPHICS_END "m"
#define ANSI_STYLE_NONE "0"
#define ANSI_STYLE_BOLD "1"
#define ANSI_STYLE_BOLD_RESET "22"
#define ANSI_STYLE_DIM "2"
#define ANSI_STYLE_DIM_RESET "22"
#define ANSI_STYLE_ITALIC "3"
#define ANSI_STYLE_ITALIC_RESET "23"
#define ANSI_STYLE_UNDERLINE "4"
#define ANSI_STYLE_DOUBLE_UNDERLINE "21"
#define ANSI_STYLE_UNDERLINE_RESET "24"
#define ANSI_STYLE_BLINK "5"
#define ANSI_STYLE_BLINK_RESET "25"
#define ANSI_STYLE_REVERSE "7"
#define ANSI_STYLE_REVERSE_RESET "27"
#define ANSI_STYLE_HIDDEN "8"
#define ANSI_STYLE_HIDDEN_RESET "28"
#define ANSI_STYLE_STRIKE "9"
#define ANSI_STYLE_STRIKE_RESET "29"

#define ANSI_FG_BLACK "30"
#define ANSI_FG_BRIGHT_BLACK "90"
#define ANSI_FG_RED "31"
#define ANSI_FG_BRIGHT_RED "91"
#define ANSI_FG_GREEN "32"
#define ANSI_FG_BRIGHT_GREEN "92"
#define ANSI_FG_YELLOW "33"
#define ANSI_FG_BRIGHT_YELLOW "93"
#define ANSI_FG_BLUE "34"
#define ANSI_FG_BRIGHT_BLUE "94"
#define ANSI_FG_MAGENTA "35"
#define ANSI_FG_BRIGHT_MAGENTA "95"
#define ANSI_FG_CYAN "36"
#define ANSI_FG_BRIGHT_CYAN "96"
#define ANSI_FG_WHITE "37"
#define ANSI_FG_BRIGHT_WHITE "97"
#define ANSI_FG_DEFAULT "39"

#define ANSI_BG_BLACK "40"
#define ANSI_BG_BRIGHT_BLACK "100"
#define ANSI_BG_RED "41"
#define ANSI_BG_BRIGHT_RED "101"
#define ANSI_BG_GREEN "42"
#define ANSI_BG_BRIGHT_GREEN "102"
#define ANSI_BG_YELLOW "43"
#define ANSI_BG_BRIGHT_YELLOW "103"
#define ANSI_BG_BLUE "44"
#define ANSI_BG_BRIGHT_BLUE "104"
#define ANSI_BG_MAGENTA "45"
#define ANSI_BG_BRIGHT_MAGENTA "105"
#define ANSI_BG_CYAN "46"
#define ANSI_BG_BRIGHT_CYAN "106"
#define ANSI_BG_WHITE "47"
#define ANSI_BG_BRIGHT_WHITE "107"
#define ANSI_BG_DEFAULT "49"

#define ANSI_FG_CODE "38"
#define ANSI_BG_CODE "48"
#define ANSI_256_CODE "5" /* ESC[38;5;{ID} */
#define ANSI_RGB_CODE "2" /* ESC[38;2;{r};{g};{b} */
#define ANSI_FG_256(_id) ANSI_FG_CODE ANSI_SEP ANSI_256_CODE ANSI_SEP #_id
#define ANSI_BG_256(_id) ANSI_BG_CODE ANSI_SEP ANSI_256_CODE ANSI_SEP #_id
#define ANSI_FG_RGB(_r, _g, _b) ANSI_FG_CODE ANSI_SEP ANSI_RGB_CODE ANSI_SEP #_r ";" #_b ";" #_g
#define ANSI_BG_RGB(_r, _g, _b) ANSI_BG_CODE ANSI_SEP ANSI_RGB_CODE ANSI_SEP #_r ";" #_b ";" #_g


#define GET_LOG_SEVERITY_COLOR(_severity)\
    (_severity == LOG_DEBUG ? ANSI_FG_WHITE : \
    (_severity == LOG_VERBOSE ? ANSI_FG_BRIGHT_WHITE : \
    (_severity == LOG_INFO ? ANSI_FG_GREEN : \
    (_severity == LOG_WARN ? ANSI_FG_YELLOW : \
    (_severity == LOG_ERROR ? ANSI_FG_RED : \
    (_severity >= LOG_FATAL ? ANSI_FG_MAGENTA : ANSI_FG_DEFAULT))))))

#define GET_LOG_SEVERITY_STYLE(_severity)\
    (_severity == LOG_DEBUG ? ANSI_STYLE_NONE : \
    (_severity == LOG_VERBOSE ? ANSI_STYLE_ITALIC : \
    (_severity == LOG_INFO ? ANSI_STYLE_NONE : \
    (_severity == LOG_WARN ? ANSI_STYLE_NONE : \
    (_severity == LOG_ERROR ? ANSI_STYLE_BOLD : \
    (_severity >= LOG_FATAL ? ANSI_STYLE_UNDERLINE : ANSI_STYLE_NONE))))))

#define GET_LOG_SEVERITY_TAG(_severity)\
    (_severity == LOG_DEBUG ? LOG_TAG_DEBUG : \
    (_severity == LOG_VERBOSE ? LOG_TAG_VERBOSE : \
    (_severity == LOG_INFO ? LOG_TAG_INFO : \
    (_severity == LOG_WARN ? LOG_TAG_WARN : \
    (_severity == LOG_ERROR ? LOG_TAG_ERROR : \
    (_severity >= LOG_FATAL ? LOG_TAG_FATAL : LOG_TAG_UNKNOWN))))))

#define GET_LOG_PREFIX(_severity) (ANSI_ESCAPE ANSI_CSI GET_LOG_SEVERITY_STYLE(_severity) ANSI_SEP GET_LOG_SEVERITY_COLOR(_severity) "m" "[" GET_LOG_SEVERITY_TAG(_severity) "]: ")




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

const char *log_get_severity_color(log_severity_t severity) {
    if (severity == LOG_DEBUG) {
        return ANSI_FG_RGB(50, 50, 50) ANSI_GRAPHICS_END;
    } else if (severity == LOG_VERBOSE) {
        return ANSI_FG_DEFAULT ANSI_GRAPHICS_END;
    } else if (severity == LOG_INFO) {
        return ANSI_FG_GREEN ANSI_GRAPHICS_END;
    } else if (severity == LOG_WARN) {
        return ANSI_FG_YELLOW ANSI_GRAPHICS_END;
    } else if (severity == LOG_ERROR) {
        return ANSI_FG_RED ANSI_GRAPHICS_END;
    } else if (severity >= LOG_FATAL) {
        return ANSI_FG_MAGENTA ANSI_GRAPHICS_END;
    } else {
        return ANSI_FG_DEFAULT ANSI_GRAPHICS_END;
    }
}

const char *log_get_severity_style(log_severity_t severity) {
    if (severity == LOG_DEBUG) {
        return ANSI_GRAPHICS_BEGIN ANSI_STYLE_ITALIC ANSI_SEP;
    } else if (severity == LOG_VERBOSE) {
        return ANSI_GRAPHICS_BEGIN ANSI_STYLE_ITALIC ANSI_SEP;
    } else if (severity == LOG_INFO) {
        return ANSI_GRAPHICS_BEGIN ANSI_STYLE_NONE ANSI_SEP;
    } else if (severity == LOG_WARN) {
        return ANSI_GRAPHICS_BEGIN ANSI_STYLE_NONE ANSI_SEP;
    } else if (severity == LOG_ERROR) {
        return ANSI_GRAPHICS_BEGIN ANSI_STYLE_BOLD ANSI_SEP;
    } else if (severity >= LOG_FATAL) {
        return ANSI_GRAPHICS_BEGIN ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE ANSI_SEP;
    } else {
        return ANSI_GRAPHICS_BEGIN ANSI_STYLE_NONE ANSI_SEP;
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
    // TODO: make ansi color/style configurable/optional
    char *end = __def_log_buffer + sizeof(__def_log_buffer);
    char *p = memccpy(__def_log_buffer, log_get_severity_style(severity), 0, sizeof(__def_log_buffer) - 1);
    p = memccpy(p - 1, log_get_severity_color(severity), 0, end - p);
    p = memccpy(p - 1, log_get_severity_tag(severity), 0, end - p);
    p = memccpy(p - 1, ": ", 0, end - p);
    p = memccpy(p - 1, msg, 0, end - p);
    p = memccpy(p - 1, ANSI_ESCAPE ANSI_CSI ANSI_RESET ANSI_GRAPHICS_END, 0, end - p);
    p = memccpy(p - 1, "\n", 0, end - p);
    
    // len_t len = strlcpy(__def_log_buffer, msg, sizeof(__def_log_buffer) - 1);
    // __def_log_buffer[len] = '\n';
    // __def_log_buffer[len + 1] = '\0';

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

void log_verbose(log_writer_t *log, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(log, LOG_VERBOSE, 0, msg, valist);
}

void verbose(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, LOG_VERBOSE, 0, msg, valist);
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