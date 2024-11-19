
#include "t3/core/log.h"
#include "t3/atomic.h"
#include "t3/core/bin.h"
#include "t3/containers/pool.h"
#include <assert.h>
#include <stdarg.h>
#include "t3/lib/nanoprintf.h"

#if OS_CAPS(CORE_LOG)


static const char LOG_TAG_DEBUG[] = "[DEBUG]";
static const char LOG_TAG_VERBOSE[] = "[VERBOSE]";
static const char LOG_TAG_INFO[] = "[INFO]";
static const char LOG_TAG_WARN[] = "[WARN]";
static const char LOG_TAG_ERROR[] = "[ERROR]";
static const char LOG_TAG_FATAL[] = "[FATAL]";
static const char LOG_TAG_UNKNOWN[] = "[UNKNOWN]";
#define LOG_TAG_MAX sizeof(LOG_TAG_VERBOSE)





/******** ANSI_LOG *********/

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

static pool_t __ansi_style_pool;
static ansi_log_t __ansi_log;

void ansi_style_init(ansi_style_t *style) {
    style->mode = ANSI_STYLE_NONE;
    style->fg_color = ANSI_FG_DEFAULT;
    style->bg_color = ANSI_BG_DEFAULT;
    style->buf[0] = '\0';
}

void ansi_style_reset(ansi_style_t *style) {
    style->mode = ANSI_STYLE_NONE;
    style->fg_color = ANSI_FG_DEFAULT;
    style->bg_color = ANSI_BG_DEFAULT;
    style->buf[0] = '\0';
}

void ansi_style_set(ansi_style_t *style, const char *mode, const char *fg_color, const char *bg_color) {
    if (mode == NULL) {
        style->mode = ANSI_STYLE_NONE;
    } else {
        style->mode = mode;
    }

    if (fg_color == NULL) {
        style->fg_color = ANSI_FG_DEFAULT;
    } else {
        style->fg_color = fg_color;
    }

    if (bg_color == NULL) {
        style->bg_color = ANSI_BG_DEFAULT;
    } else {
        style->bg_color = bg_color;
    }

    char *end = style->buf + sizeof(style->buf);
    // TODO: necessary to reset graphics first?
    char *p = memccpy(style->buf, ANSI_GRAPHICS_BEGIN ANSI_RESET ANSI_GRAPHICS_END, 0, sizeof(style->buf) - 1);
    char *reset_end = p;
    if (style->mode != NULL || style->fg_color != NULL || style->bg_color != NULL) {
        p = memccpy(p - 1, ANSI_GRAPHICS_BEGIN, 0, end - p);
    
        if (mode != NULL) {
            p = memccpy(p - 1, style->mode, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (fg_color != NULL) {
            p = memccpy(p - 1, style->fg_color, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (bg_color != NULL) {
            p = memccpy(p - 1, style->bg_color, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        // p - 2 to remove the last separator
        p = memccpy(p - 2, ANSI_GRAPHICS_END, 0, end - p);
    }
}

static char *__ansi_style_revert_mode(ansi_style_t *style) {
    uint8_t mode_len = strnlen(style->mode, sizeof(style->buf)) - 1;
    char revert_buf[16];
    char *end = revert_buf + sizeof(revert_buf);
    memccpy(revert_buf, ANSI_GRAPHICS_BEGIN, 0, sizeof(revert_buf) - 1);
    uint8_t p = sizeof(ANSI_GRAPHICS_BEGIN) - 1;


    for (int i = p; i < mode_len; i++) {
        if (style->mode[i] == ';') {
            // echo separators
            revert_buf[p++] = ';';
            // p = memccpy(p - 1, ';', 0, end - p);
        } else if (style->mode[i] == '0') {
            // no special revert needed for reset
            revert_buf[p++] = '0';
            // p = memccpy(p - 1, '\0', 0, end - p);
        } else {
            revert_buf[p++] = '2';
            // p = memccpy(p - 1, '2', 0, end - p);

            if (style->mode[i] == '1') {
                // bold is reset with 22m
                revert_buf[p++] = '2';
                // p = memccpy(p - 1, '2', 0, end - p);
            } else {
                // everything else is reset with 2?m where ? is the mode char
                // i.e. italic (3m) is reset with 23m, etc.
                revert_buf[p++] = style->mode[i];
                // p = memccpy(p - 1, style->mode[i], 0, end - p);
            }
        }
    }
    revert_buf[p++] = (ANSI_GRAPHICS_END)[0];
    revert_buf[p] = '\0';
    // p = memccpy(p - 1, ANSI_GRAPHICS_END, 0, end - p);
    memccpy(style->buf, revert_buf, 0, sizeof(style->buf));
    return style->buf;
}

static void __ansi_style_dispose(ansi_style_t *style) {
    ansi_style_reset(style);
    pool_return(&__ansi_style_pool, style);
}

void ansi_log_init(ansi_log_t *self, log_writer_t *log) {
    if (log == NULL || log->stream == NULL || 
        !log->stream->can_seek(log->stream, STREAM_CHANNEL_WRITE) || 
        !log->stream->can_write(log->stream)) {
        error(CODE_INVALID_PARAM, "ansi_log_init: stream is null or not seekable or not writable");
        return;
    }
    self->log = log;
    // TODO: field is redundant, just use log->stream
    self->stream = log->stream;
    stack_create_args_t args = STACK_CREATE_ARGS_DEF();
    debug_name_set(&args, "style_stack");
    args.init_capacity = 4;
    stack_init(&self->style_stack, &args);
    ansi_log_reset(self);
}

void ansi_log_reset(ansi_log_t *self) {
    self->stream->seek(self->stream, STREAM_CHANNEL_ANY, 0, NULL);
    ansi_style_reset(&self->def_style);
}

void ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color) {
    ansi_style_t *style = pool_take(&__ansi_style_pool);
    ansi_style_set(style, mode, fg_color, bg_color);
    stack_push(&self->style_stack, style);
    
    self->stream->write(self->stream, self->def_style.buf, strnlen(self->def_style.buf, sizeof(self->def_style.buf)));

    // self->stream->write(self->stream, ANSI_ESCAPE ANSI_CSI ANSI_GRAPHICS_BEGIN, sizeof(ANSI_ESCAPE ANSI_CSI ANSI_GRAPHICS_BEGIN));
    // self->stream->write(self->stream, style_code, strlen(style_code));
    // self->stream->write(self->stream, ANSI_SEP, sizeof(ANSI_SEP));
    // self->stream->write(self->stream, color_code, strlen(color_code));
    // self->stream->write(self->stream, ANSI_GRAPHICS_END, sizeof(ANSI_GRAPHICS_END));
}

void ansi_log_style_end(ansi_log_t *self) {
    if (self->style_stack.count > 0) {
        ansi_style_t *style = stack_pop(&self->style_stack);
        // revert any modes that were set by the prev style
        __ansi_style_revert_mode(style);
        self->stream->write(self->stream, style->buf, strnlen(style->buf, sizeof(style->buf)));

        ansi_style_reset(style);
        pool_return(&__ansi_style_pool, style);

        if (stack_peek(&self->style_stack) != NULL) {
            ansi_style_t *style = stack_peek(&self->style_stack);
            self->stream->write(self->stream, style->buf, strnlen(style->buf, sizeof(style->buf)));
        } else {
            self->stream->write(self->stream, self->def_style.buf, strnlen(self->def_style.buf, sizeof(self->def_style.buf)));
        }
    } else {
        warn("ansi_log_style_end: style_stack is empty");
    }
}

void ansi_log_style_text(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color) {
    ansi_style_t style;
    //create a temp style to write the text
    ansi_style_set(&style, mode, fg_color, bg_color);
    self->stream->write(self->stream, style.buf, strnlen(style.buf, sizeof(style.buf)));
    // write the text itself
    self->stream->write(self->stream, text, strnlen(text, strlen(text)));
    // revert the temp style
    __ansi_style_revert_mode(&style);
    self->stream->write(self->stream, style.buf, strnlen(style.buf, sizeof(style.buf)));
    // return to the default style
    self->stream->write(self->stream, self->def_style.buf, strnlen(self->def_style.buf, sizeof(self->def_style.buf)));
}

void ansi_log_write(ansi_log_t *self, char *text) {
    stream_write_str(self->stream, text, true);
}

void ansi_log_writef(ansi_log_t *self, char *text, ...) {
    va_list valist;
    va_start(valist, text);
    ansi_log_vwrite(self, text, valist);
    va_end(valist);
}

void ansi_log_vwrite(ansi_log_t *self, char *text, va_list valist) {
    char buf[256];
    int len = vsnprintf(buf, sizeof(buf), text, valist);
    self->stream->write(self->stream, buf, len);
}



/******** LOG_WRITER *********/

#define LOG_DEF_BUFFER_SIZE 512
#define LOG_INDENT_CHARS "    "
#define LOG_MAX_INDENT 24

// static pool_t __log_entry_pool;

const int INDENT_SIZE = sizeof(LOG_INDENT_CHARS) - 1;

// TODO: stream implementation to read/write log from streams

static char __def_log_buffer[LOG_DEF_BUFFER_SIZE];
static blob_t __def_log_blob;
static stream_t __def_log_stream;

log_config_t def_log_config = {
    .threshold = DEF_LOG_SEVERITY, 
    .panic_on_fatal = true, 
    .clock = NULL, 
    .print_timestamp = false,
    .indent = 0,
    .log_counter = 0,
// #if OS_CAPS(CORE_EVENTS)
//     .on_before_write = {0},
//     .on_write = {0},
// #endif
    .prefix = NULL
};
log_writer_t def_log = { 
    .config = &def_log_config,
    .stream = &__def_log_stream
};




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

const char *log_get_severity_fg_color(log_severity_t severity) {
    if (severity == LOG_DEBUG) {
        return ANSI_FG_RGB(50, 50, 50);
    } else if (severity == LOG_VERBOSE) {
        return ANSI_FG_DEFAULT;
    } else if (severity == LOG_INFO) {
        return ANSI_FG_GREEN;
    } else if (severity == LOG_WARN) {
        return ANSI_FG_YELLOW;
    } else if (severity == LOG_ERROR) {
        return ANSI_FG_RED;
    } else if (severity >= LOG_FATAL) {
        return ANSI_FG_MAGENTA;
    } else {
        return ANSI_FG_DEFAULT;
    }
}

const char *log_get_severity_bg_color(log_severity_t severity) {
    return ANSI_BG_DEFAULT;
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

ansi_style_t *log_get_severity_ansi_style(log_severity_t severity) {
    ansi_style_t *style = pool_take(&__ansi_style_pool);
    ansi_style_set(style, log_get_severity_style(severity), log_get_severity_fg_color(severity), NULL);
    return style;
}

static void __init_def_log() {
    pool_create_args_t pool_args = POOL_CREATE_ARGS_DEF();
    debug_name_set(&pool_args, "ansi_style_pool");
    pool_args.init_capacity = 4;
    pool_args.mem = mem;
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(ansi_style_t) };
    pool_args.item_init.prealloc = true;
    log_config_t log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    log_config.threshold = LOG_NONE;
    pool_init(&__ansi_style_pool, &pool_args);

    // pool_args.debug_name = "log_entry_pool";
    // pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(log_entry_t) };
    // pool_init(&__log_entry_pool, &pool_args);

    blob_init(&__def_log_blob, __def_log_buffer, sizeof(__def_log_buffer), false);
    bin_stream_init_blob(&__def_log_stream, &__def_log_blob, NULL, DATABOUNDS_ERROR);

    log_writer_create_args_t def_args = LOG_WRITER_CREATE_ARGS_DEF();
    def_args.stream = &__def_log_stream;
    def_args.use_shared_buffer = true;
    log_writer_init(&def_log, &def_args);

    ansi_log_init(&__ansi_log, &def_log);
}

__initializer__(logging,
    __initialize__(atomic_ops);
    __initialize__(hal_logging);
    __init_def_log();    
)

log_writer_t *log_writer_init(log_writer_t *log, log_writer_create_args_t *args) {
    if (log->config == NULL) {
        log->config = mem->alloc0(sizeof(log_config_t));
    }
    
    log->config->threshold = args->threshold;
    log->config->prefix = NULL;
    log->config->indent = 0;
    log->config->log_counter = 0;
    log->stream = args->stream;
    log->config->panic_on_fatal = args->panic_on_fatal;

    if (log->stream == NULL) {
        if (args->use_shared_buffer) {
            log->stream = &__def_log_stream;
        } else {
            log->stream = bin_stream_create(LOG_DEF_BUFFER_SIZE, DATABOUNDS_ERROR, true);
        }
    }

#if OS_CAPS(CORE_TIME)
    log->config->print_timestamp = args->print_timestamp;
    log->config->clock = args->clock;
    // if (log->clock == NULL) {
    //     log->clock = stopwatch_create(TIME_PREC_US, true);
    // }
#endif

// #if OS_CAPS(CORE_EVENTS)
//     event_init(&log->config->on_write);
//     event_init(&log->config->on_before_write);
// #endif

    hal_log_writer_init(log);

    return log;
}

WEAK void hal_log_writer_init(log_writer_t *log) {
}

WEAK code_t hal_log_write(log_writer_t *log, log_config_t *config, char *msg, log_severity_t sev) {
    printf(msg);
    return CODE_SUCCESS;
}

WEAK code_t hal_log_writef(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    code_t result = CODE_UNHANDLED;
    static int len;
    const char *tag = log->config->prefix;
    // static time_base_t time;

    if (msg == NULL) {
        msg = "(empty msg)";
    }

    int pbuf = 0;
    char buf[LOG_DEF_BUFFER_SIZE];

    for (int i = 0; i < log->config->indent; i++) {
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
    // if (log->print_timestamp && log->clock != NULL) {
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
        result = hal_log_write(log, config, buf, severity);
#endif
    }

    return result;
}

// void log_write_entry(log_writer_t *log, log_entry_t *entry) {
//     if (entry == NULL) {
//         return;
//     }

//     if (entry->severity < log->threshold) {
//         return;
//     }

//     log_write(log, entry->severity, entry->code, entry->msg, entry->valist);
// }

// int my_sprintf(char *buf, const char *fmt, ...) {
//     va_list args;
//     int len = 0;

//     va_start(args, fmt);

//     while (*fmt) {
//         if (*fmt == '%') {
//             fmt++; // skip the `%` symbol
//             char type = *fmt; // extract the format specifier
//             va_arg(args, int); // retrieve the variable value
//             // format the value according to the specified type
//             // ...
//             len += strlen(formatted_value); // update the buffer length
//         }
//         fmt++; // advance to the next character in the format string
//     }

//     va_end(args);

//     // append a null character to mark the buffer end
//     buf[len++] = '\0';

//     return len;
// }


void log_write(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    if (!__is_initialized) {
        return;
    }

    if (log == NULL) {
        log = &def_log;
    } else {
        
    }

    if (config == NULL) {
        config = log->config;
        if (config == NULL) {
            config = &def_log_config;
        }
    }
    
    if (severity < log->config->threshold) {
        return;
    }

    // stream_t *stream = config->stream == NULL ? log->stream : config->stream;
    stream_t *stream = log->stream;

    // TODO: make line breaks configurable?
    // TODO: use macros for log calls to allow including file and line number, optional line breaks, etc.
    // would eliminate the need for this buffer copying simply to add a line break char
    // TODO: make ansi color/style configurable/optional

    // TODO: handle oversized message better... break into chunks and stitch them together
    // ensuring that the end style and newline are written at the end of the last chunk
    int max = -1;
    if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        max = stream->get_len(stream, STREAM_CHANNEL_WRITE);
    } else {
        max = LOG_DEF_BUFFER_SIZE;
    }

    
    
    ansi_style_t *style = log_get_severity_ansi_style(severity);
    ansi_log_reset(&__ansi_log); // resets strean to beginning
    ansi_log_style_begin(&__ansi_log, style->mode, style->fg_color, style->bg_color);
    
    stream_write_strn(stream, style->buf, sizeof(style->buf), false);
    stream_write_str(stream, log_get_severity_tag(severity), false);
    stream_write_str(stream, ": ", false);
    stream_write_str(stream, msg, false);

    int remaining = stream_remaining(stream, STREAM_CHANNEL_WRITE);
    ansi_log_style_end(&__ansi_log);

    if (stream_write_str(stream, "\n", true) == CODE_STREAM_NOT_WRITABLE) {
        if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
            // if it's a seekable stream, we can just seek back 2 bytes to overwrite the last char
            stream->seek(stream, STREAM_CHANNEL_WRITE, stream->get_pos(stream, STREAM_CHANNEL_WRITE) - 2, NULL);
            stream_write_str(stream, "\n", true);
        } else {
            // going to end up truncating the message and missing a newline...
            // warn(CODE_STREAM_NOT_SEEKABLE, "log_write: failed to seek to beginning of stream");
        }
    }
    
    if (stream->can_read(stream)) {
        char *p = NULL;
        stream->seek(stream, STREAM_CHANNEL_READ, 0, (void**)&p);
        if (p != NULL) {
            // printf(p);
            hal_log_writef(log, config, severity, code, p, valist);
        } else {
            error(CODE_STREAM_NOT_READABLE, "log_write: failed to read from stream");
        }
    } else {
        error(CODE_STREAM_NOT_READABLE, "log_write: stream is not readable");
    }

    // char *end = __def_log_buffer + sizeof(__def_log_buffer);
    // char *p = memccpy(__def_log_buffer, style->buf, 0, sizeof(__def_log_buffer) - 1);
    // // char *p = memccpy(__def_log_buffer, log_get_severity_style(severity), 0, sizeof(__def_log_buffer) - 1);
    // // p = memccpy(p - 1, log_get_severity_fg_color(severity), 0, end - p);
    // // p = memccpy(p - 1, ANSI_GRAPHICS_END, 0, end - p);
    // p = memccpy(p - 1, log_get_severity_tag(severity), 0, end - p);
    // p = memccpy(p - 1, ": ", 0, end - p);
    // p = memccpy(p - 1, msg, 0, end - p);
    // p = memccpy(p - 1, ANSI_ESCAPE ANSI_CSI ANSI_RESET ANSI_GRAPHICS_END, 0, end - p);
    // p = memccpy(p - 1, "\n", 0, end - p);
    // hal_log_writef(log, config, severity, code, __def_log_buffer, valist);

    va_end(valist);

    __ansi_style_dispose(style);
}


// const char *__markdown_escape_chars = "\\`*_{}[]()<>/#+-.!|%";

// void log_markdown(log_writer_t *log, log_severity_t severity, char *msg, ...) {
//     len_t max = 0;
//     if (log->stream->can_seek(log->stream)) {
//         max = log->stream->get_len(log->stream);
//     } else {
//         max = LOG_DEF_BUFFER_SIZE;
//     }

//     len_t n = 0;

//     const char *p = msg;
//     char in = '\0';
//     char out = '\0';
//     bool escape_next = false;
//     uint8_t hlvl_open = 0;
//     uint8_t hlvl_close = 0;
//     const char *heading_start = NULL;
//     uint8_t slvl_open = 0;
//     uint8_t slvl_close = 0;
//     const char *style_start = NULL;
//     uint8_t stlvl_open = 0;
//     uint8_t stlvl_close = 0;
//     const char *strike_start = NULL;
//     uint8_t clvl_open = 0;
//     uint8_t clvl_close = 0;
//     const char *code_start = NULL;
//     uint8_t bqlvl = 0;
//     const char *open_tag_start = NULL;
//     const char *open_tag_end = NULL;
//     const char *close_tag_start = NULL;
//     const char *close_tag_end = NULL;
//     bool tag_terminated = false;
//     const char *link_text_start = NULL;
//     const char *link_text_end = NULL;
//     const char *link_url_start = NULL;
//     const char *link_url_end = NULL;

//     va_list val;
//     va_start(val, msg);
//     npf_bufputc_ctx_t bufputc_ctx;
//     npf_cnt_putc_ctx_t cnt_putc_ctx;
//     npf_begin_stream(&bufputc_ctx, &cnt_putc_ctx, log->stream, max);

//     while (*p != '\0' && n < max) {
//         in = *p;

//         if (escape_next) {
//             char *esc_char = memchr(__markdown_escape_chars, in, strlen(__markdown_escape_chars));

//             if (esc_char == NULL) {
//                 // TODO: error here? or just ignore? or print a literal?
//                 out = '\\';
//             } else {
//                 out = *esc_char;
//             }
//         } else {
//             if (in == '\\') {
//                 if (escape_next) {
//                     out = '\\';
//                 } else {
//                     escape_next = true;
//                 }
//             } else if (in == '%') {
//                 const char *end = npf_format(&bufputc_ctx, &cnt_putc_ctx, p, val);
//                 if (p == end) {
//                     // failed to format, just print the char
//                     error(CODE_FORMAT_ERROR, "log_markdown: failed to format string variable at %p", p);
//                 } else {
//                     n += (end - p);
//                     p = end;
//                     continue;
//                 }
//             } else if (in == '*') {
//                 if (slvl_open > 0) {
//                     slvl_close++;

//                     if (slvl_close == slvl_open) {
//                         len_t content_len = (p - slvl_close) - (style_start + slvl_open);
//                         if (content_len > 0) {
//                             char content_buf[content_len];
//                             memccpy(content_buf, link_text_start, 0, content_len);

//                             if (slvl_open == 1) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_ITALIC, NULL, NULL);
//                             } else if (slvl_open == 2) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
//                             } else {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, NULL, NULL);
//                             }
//                         }
//                         style_start = NULL;
//                         slvl_open = 0;
//                         slvl_close = 0;
//                     }
//                 } else {
//                     slvl_open++;
//                     if (style_start == NULL) {
//                         style_start = p;
//                     }
//                 }
//             } else if (in == '#') {
//                 if (hlvl_open > 0) {
//                     hlvl_close++;

//                     if (hlvl_close == hlvl_open) {
//                         len_t content_len = (p - hlvl_close) - (heading_start + hlvl_open);
//                         if (content_len > 0) {
//                             char content_buf[content_len];
//                             memccpy(content_buf, link_text_start, 0, content_len);

//                             // TODO: heading styles? bold/underline text with special fg/bg colors
//                             // and prefix/suffix chars to make them stand out? maybe line breaks
//                             // before and/or after?
//                             if (hlvl_open == 1) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
//                             } else if (hlvl_open == 2) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
//                             } else {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
//                             }
//                         }
//                         heading_start = NULL;
//                         hlvl_open = 0;
//                         hlvl_close = 0;
//                     }
//                 } else {
//                     hlvl_open++;
//                     if (heading_start == NULL) {
//                         heading_start = p;
//                     }
//                 }
//             } else if (in == '~') {
//                 if (stlvl_open > 0) {
//                     stlvl_close++;

//                     if (stlvl_close == stlvl_open) {
//                         len_t content_len = (p - stlvl_close) - (strike_start + stlvl_open);
//                         if (content_len > 0) {
//                             char content_buf[content_len];
//                             memccpy(content_buf, link_text_start, 0, content_len);

//                             // TODO: use this syntax for underline/strikethrough?
//                             if (stlvl_open == 1) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
//                             } else if (stlvl_open == 2) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_STRIKE, NULL, NULL);
//                             } else {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_DOUBLE_UNDERLINE, NULL, NULL);
//                             }
//                         }
//                         strike_start = NULL;
//                         stlvl_open = 0;
//                         stlvl_close = 0;
//                     }
//                 } else {
//                     stlvl_open++;
//                     if (strike_start == NULL) {
//                         strike_start = p;
//                     }
//                 }
//             } else if (in == '`') {
//                 if (clvl_open > 0) {
//                     clvl_close++;

//                     if (clvl_close == clvl_open) {
//                         len_t content_len = (p - clvl_close) - (code_start + clvl_open);
//                         if (content_len > 0) {
//                             char content_buf[content_len];
//                             memccpy(content_buf, link_text_start, 0, content_len);

//                             if (clvl_open == 1) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_ITALIC, NULL, NULL);
//                             } else if (clvl_open == 2) {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
//                             } else {
//                                 ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, NULL, NULL);
//                             }
//                         }
//                         code_start = NULL;
//                         clvl_open = 0;
//                         clvl_close = 0;
//                     }
//                 } else {
//                     clvl_open++;
//                     if (code_start == NULL) {
//                         code_start = p;
//                     }
//                 }
//             } else if (in == '[') {
//                 if (link_text_start != NULL) {
//                     // TODO: does [[ anything ]] mean anything?
//                     link_text_start = p;
//                 } else {
//                     link_text_start = p;
//                 }
//             } else if (in == ']') {
//                 if (link_text_start != NULL) {
//                     // TODO: link text... use for underline?
//                     link_text_end = p;

//                     len_t content_len = (link_text_end - 1) - (link_text_start + 1);
//                     if (content_len > 0) {
//                         char content_buf[content_len];
//                         memccpy(content_buf, link_text_start, 0, content_len);
//                         ansi_log_style_text(&log->ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
//                     }
//                     link_text_start = NULL;
//                     link_text_end = NULL;
//                 } else {
//                     // TODO: error here? or just ignore? or print a literal?
//                     out = in;
//                 }
//             } else if (in == '(') {
//                 if (link_url_start != NULL) {
//                     // TODO: does [[ anything ]] mean anything?
//                     link_url_start = p;
//                 } else {
//                     link_url_start = p;
//                 }
//             } else if (in == ')') {
//                 if (link_url_start != NULL) {
//                     // TODO: link text... use for underline?
//                     link_url_end = p;

//                     len_t content_len = (link_url_end - 1) - (link_text_start + 1);
//                     if (content_len > 0) {
//                         char tag_content_buf[content_len];
//                         memccpy(tag_content_buf, link_text_start, 0, content_len);
//                         log->stream->write_byte(log->stream, "(");
//                         ansi_log_style_text(&log->ansi, tag_content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
//                         log->stream->write_byte(log->stream, ")");
//                     }
//                     link_url_start = NULL;
//                     link_url_end = NULL;
//                 } else {
//                     // TODO: error here? or just ignore? or print a literal?
//                     out = in;
//                 }
//             } else if (in == '/') {
//                 if (close_tag_start != NULL) {
//                     if (close_tag_start == p - 1) {
//                         // tag is properly closed
//                         tag_terminated = true;
//                     } else {
//                         // tag is not properly closed
//                     }
//                 } else {
//                     // TODO: error here? or just ignore? or print a literal?
//                     out = in;
//                 }
//             } else if (in == '<') {
//                 if (open_tag_start == NULL) {
//                     open_tag_start = p;
//                 } else {
//                     close_tag_start = p;
//                 }
//             } else if (in == '>') {
//                 if (close_tag_start != NULL) {
//                     // close of end tag, can now process the tag
//                     close_tag_end = p;

//                     char open_tag[(open_tag_start + 1) - (open_tag_end - 1)];
//                     memccpy(open_tag, open_tag_start, 0, open_tag_start - open_tag_end);
//                     char close_tag[(close_tag_start + tag_terminated + 1) - (close_tag_end - 1)];
//                     memccpy(close_tag, close_tag_start, 0, close_tag_start - close_tag_end);
//                     uint8_t tag_len = strnlen(open_tag, sizeof(open_tag));

//                     if (strncmp(open_tag, close_tag, sizeof(open_tag)) == 0) {
//                         // open/close tags agree, process tag contents
//                         len_t tag_content_len = close_tag_start - open_tag_end;
//                         if (tag_content_len > 0) {
//                             char tag_content_buf[tag_content_len];
//                             memccpy(tag_content_buf, open_tag_end, 0, tag_content_len);

//                             if (strncmp(open_tag, "code", tag_len) == 0) {
//                                 // TODO: code blocks?
//                             } else if (strncmp(open_tag, "b", tag_len) == 0) {
//                                 ansi_log_style_text(&log->ansi, tag_content_buf, ANSI_STYLE_BOLD, NULL, NULL);
//                             } else if (strncmp(open_tag, "u", tag_len) == 0) {
//                                 ansi_log_style_text(&log->ansi, tag_content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
//                             } else {
//                                 // TODO: error here? or just ignore? or print a literal?
//                                 try(log->stream->write(log->stream, tag_content_buf, tag_content_len));
//                             }
//                         } else {
//                             // empty tag, ignore? warn?
//                         }
//                     } else {
//                         // open/close tags do not agree, error, or multi-tag support?...
//                     }

//                     open_tag_start = NULL;
//                     open_tag_end = NULL;
//                     close_tag_start = NULL;
//                     close_tag_end = NULL;
//                     tag_terminated = false;
//                 } else if (open_tag_start != NULL) {
//                     open_tag_end = p;
//                 } else {
//                     // TODO: blockquote??
//                     // TODO: error here? or just ignore? or print a literal?
//                     bqlvl++;
//                     out = in;
//                 }
//             } else {
//                 out = in;
//             }
//         }

//         if (out != '\0') {
//             try(log->stream->write_byte(log->stream, &out));
//         }
//         out = '\0';
//         n++;
//     }
//     try(log->stream->write_byte(log->stream, "\n"));
// }

void log_indent_to(log_config_t *config, short indent_to) {
    if (indent_to < 0) {
        config->indent = 0;
    } else if (indent_to > LOG_MAX_INDENT) {
        config->indent = LOG_MAX_INDENT;
    } else {
        config->indent = indent_to;
    }
}

void log_indent(log_config_t *config, short indent_by) {
    log_indent_to(config, config->indent + indent_by);
}

void indent(short indent_by) {
    log_indent(&def_log_config, indent_by);
}

void indent_to(short indent_to) {
    log_indent_to(&def_log_config, indent_to);
}

char log_header1_open[]     = "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!";
char log_header1_close[]    = "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^";
char log_header2_open[]     = "=========================================================";
char *log_header2_close     = log_header2_open;
char log_header3_open[]     = "---------------------------------------------------------";
char *log_header3_close     = log_header3_open;

const va_list valist_empty = {0};

void log_header(log_config_t *config, char *msg, char *open, char *close, va_list valist) {
    if (msg == NULL) {
        return;
    }
    
    log_write(NULL, config, LOG_INFO, 0, open, valist_empty);
    log_write(NULL, config, LOG_INFO, 0, msg, valist);
    log_write(NULL, config, LOG_INFO, 0, close, valist_empty);
}

void log_header1(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(config, msg, log_header1_open, log_header1_close, valist);
    va_end(valist);
}

void header1(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(&def_log_config, msg, log_header1_open, log_header1_close, valist);
    va_end(valist);
}

void log_header2(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(config, msg, log_header2_open, log_header2_close, valist);
    va_end(valist);
}

void header2(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(&def_log_config, msg, log_header2_open, log_header2_close, valist);
    va_end(valist);
}

void log_header3(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(config, msg, log_header3_open, log_header3_close, valist);
    va_end(valist);
}

void header3(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(&def_log_config, msg, log_header3_open, log_header3_close, valist);
    va_end(valist);
}

void log_debug(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, config, LOG_DEBUG, 0, msg, valist);
    va_end(valist);
}

void debug(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, NULL, LOG_DEBUG, 0, msg, valist);
    va_end(valist);
}

void log_verbose(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, config, LOG_VERBOSE, 0, msg, valist);
    va_end(valist);
}

void verbose(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, NULL, LOG_VERBOSE, 0, msg, valist);
    va_end(valist);
}

void log_info(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, config, LOG_INFO, 0, msg, valist);
    va_end(valist);
}

void info(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, NULL, LOG_INFO, 0, msg, valist);
    va_end(valist);
}

void log_warn(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, config, LOG_WARN, 0, msg, valist);
    va_end(valist);
}

void warn(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, NULL, LOG_WARN, 0, msg, valist);
    va_end(valist);
}

code_t log_error(log_config_t *config, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, config, LOG_ERROR, code, msg, valist);
    va_end(valist);
    return code;
}

code_t error(code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, NULL, LOG_ERROR, code, msg, valist);
    va_end(valist);
    return code;
}

code_t log_fatal(log_config_t *config, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, config, LOG_FATAL, code, msg, valist);
    va_end(valist);
    return code;
}

code_t fatal(code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_write(NULL, NULL, LOG_FATAL, code, msg, valist);
    va_end(valist);
    return code;
}





/********* BIN PRINTING *********/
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

char *bin8(char b) {
    return bin(&b, 8, BYTE_ORDER_MSB, BIT_ORDER_LSB);
}

#endif