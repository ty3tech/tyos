
#include "t3/core/log.h"
#include "t3/atomic.h"
#include "t3/core/bin.h"
#include "t3/containers/pool.h"
#include <assert.h>
#include <stdarg.h>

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

static pool_t __ansi_style_pool;
static ansi_log_t __ansi_log_def;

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

    // TODO: can we get rid of buffer and write directly to stream?
    char *end = style->buf + sizeof(style->buf);
    // TODO: necessary to reset graphics first?
    // char *p = memccpy(style->buf, ANSI_GRAPHICS_BEGIN ANSI_RESET ANSI_GRAPHICS_END, 0, sizeof(style->buf) - 1);
    char *p = style->buf;
    if (style->mode != NULL || style->fg_color != NULL || style->bg_color != NULL) {
        p = memccpy(p, ANSI_GRAPHICS_BEGIN, 0, end - p);
    
        if (style->mode != NULL) {
            p = memccpy(p - 1, style->mode, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (style->fg_color != NULL) {
            p = memccpy(p - 1, style->fg_color, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (style->bg_color != NULL) {
            p = memccpy(p - 1, style->bg_color, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        // p - 2 to remove the last separator
        p = memccpy(p - 2, ANSI_GRAPHICS_END, 0, end - p);
    } else {
        // shouldn't ever reach here, at least one of the fields must be set
        // defaults should ensure that all fields are actually set
        p[0] = '\0';
    }
}

static char *__ansi_style_revert_mode(ansi_style_t *style) {
    if (style->mode == NULL) {
        return NULL;
    }

    uint8_t mode_len = strnlen(style->mode, sizeof(style->buf));

    if (mode_len < 1 || style->mode[0] == '\0') {
        return NULL;
    }
    
    char revert_buf[16];
    char *end = revert_buf + sizeof(revert_buf);
    memccpy(revert_buf, ANSI_GRAPHICS_BEGIN, 0, sizeof(revert_buf) - 1);
    uint8_t p = sizeof(ANSI_GRAPHICS_BEGIN) - 1;

    // TODO: can we get rid of buffer and write directly to stream?
    for (int i = p; i < mode_len; i++) {
        if (style->mode[i] == '\0') {
            break;
        }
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

void ansi_log_init(ansi_log_t *self, log_writer_t *log, bool auto_flush, bool auto_newline, log_severity_t severity, code_t code) {
    if (log == NULL || log->stream == NULL || 
        !log->stream->can_seek(log->stream, STREAM_CHANNEL_WRITE) || 
        !log->stream->can_write(log->stream)) {
        error(CODE_INVALID_PARAM, "ansi_log_init: stream is null or not seekable or not writable");
        return;
    }
    self->log = log;
    self->auto_flush = auto_flush;
    self->auto_newline = auto_newline;
    self->severity = severity;
    self->code = code;
    stack_create_args_t args = STACK_CREATE_ARGS_DEF();
    debug_name_set(&args, "style_stack");
    args.init_capacity = 4;
    stack_init(&self->style_stack, &args);
    ansi_log_reset(self);
}

void ansi_log_reset(ansi_log_t *self) {
    self->log->stream->seek(self->log->stream, STREAM_CHANNEL_ANY, 0, NULL);
    ansi_style_set(&self->def_style, NULL, NULL, NULL);
}

void ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color) {
    ansi_style_t *style = pool_take(&__ansi_style_pool);
    ansi_style_set(style, mode, fg_color, bg_color);
    stack_push(&self->style_stack, style);
    
    stream_write_strln(self->log->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);

    // if (self->auto_flush) {
    //     hal_log_stream(self->log, self->log->config, self->severity, self->code, self->log->stream, valist_empty);
    // }
}

void ansi_log_style_end(ansi_log_t *self) {
    ansi_style_t *style = NULL;

    if (self->style_stack.count > 0) {
        style = stack_pop(&self->style_stack);
        // revert any modes that were set by the prev style
        __ansi_style_revert_mode(style);
        // self->stream->write(self->stream, style->buf, strnlen(style->buf, sizeof(style->buf)));
        stream_write_strln(self->log->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);

        ansi_style_reset(style);
        pool_return(&__ansi_style_pool, style);

        // if there is another style on the stack, use it
        style = stack_peek(&self->style_stack);
    } else {
        warn("ansi_log_style_end: style_stack is empty");
    }

    if (style == NULL) {
        // if there is no style left on the stack use the default style
        style = &self->def_style;
    }
    stream_write_strln(self->log->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);

    if (self->auto_flush) {
        ansi_log_flush(self, self->auto_newline);
    }
}

void ansi_log_style_print(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, ...) {
    va_list valist;
    va_start(valist, bg_color);
    ansi_log_style_printv(self, text, mode, fg_color, bg_color, valist);
    va_end(valist);
}

void ansi_log_style_printv(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, va_list valist) {
    ansi_style_t style;
    //create a temp style to write the text
    ansi_style_set(&style, mode, fg_color, bg_color);
    stream_write_strn(self->log->stream, style.buf, sizeof(style.buf), false);
    // write the text itself
    if (valist_is_empty(valist)) {
        stream_write_str(self->log->stream, text, false);
    } else {
        stream_write_strv(self->log->stream, text, false, valist);
    }
    // revert the temp style
    __ansi_style_revert_mode(&style);
    stream_write_strn(self->log->stream, style.buf, sizeof(style.buf), false);

    // return to the previous style
    ansi_style_t *rev_style = stack_peek(&self->style_stack);
    if (rev_style == NULL) {
        rev_style = &self->def_style;
    }

    stream_write_strn(self->log->stream, rev_style->buf, sizeof(rev_style->buf), false);

    if (self->auto_flush) {
        ansi_log_flush(self, self->auto_newline);
    }       
}

void ansi_log_print(ansi_log_t *self, char *text) {
    ansi_log_printv(self, text, valist_empty);
}

void ansi_log_printf(ansi_log_t *self, char *text, ...) {
    va_list valist;
    va_start(valist, text);
    ansi_log_printv(self, text, valist);
    va_end(valist);
}

void ansi_log_printv(ansi_log_t *self, char *text, va_list valist) {
    if (valist_is_empty(valist)) {
        stream_write_str(self->log->stream, text, false);
    } else {
        stream_write_strv(self->log->stream, text, false, valist);
    }

    // if (self->auto_flush) {
    //     ansi_log_flush(self, self->auto_newline);
    // }
}

code_t ansi_log_flush(ansi_log_t *self, bool add_newline) {
    if (add_newline) {
        stream_write_str(self->log->stream, "\n", true);
    } else {
        stream_write_str(self->log->stream, "", true);
    }
    return log_writer_flush(self->log, self->severity, self->code);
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

const char *ansi_style_get_severity_mode(log_severity_t severity) {
    if (severity == LOG_DEBUG) {
        return ANSI_STYLE_ITALIC;
    } else if (severity == LOG_VERBOSE) {
        return ANSI_STYLE_ITALIC;
    } else if (severity == LOG_INFO) {
        return ANSI_STYLE_NONE;
    } else if (severity == LOG_WARN) {
        return ANSI_STYLE_NONE;
    } else if (severity == LOG_ERROR) {
        return ANSI_STYLE_BOLD;
    } else if (severity >= LOG_FATAL) {
        return ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE;
    } else {
        return ANSI_STYLE_NONE;
    }
}

const char *ansi_style_get_severity_fg_color(log_severity_t severity) {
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

const char *ansi_style_get_severity_bg_color(log_severity_t severity) {
    return ANSI_BG_DEFAULT;
}

ansi_style_t *log_get_severity_ansi_style(log_severity_t severity) {
    ansi_style_t *style = pool_take(&__ansi_style_pool);
    ansi_style_set(style, ansi_style_get_severity_mode(severity), ansi_style_get_severity_fg_color(severity), NULL);
    return style;
}





/********* HAL_LOG_DEFAULTS *********/
WEAK void hal_log_writer_init(log_writer_t *log) {
}

// WEAK code_t hal_log_write(log_writer_t *log, log_config_t *config, char *msg, log_severity_t sev) {
//     printf(msg);
//     return CODE_SUCCESS;
// }

WEAK code_t hal_log_write(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    // TODO: rewrite this to reflect the new log writer/stream system
    // i.e. tag, indent, severity, etc. should already be handled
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
        result = hal_log_write(log, config, severity, code, buf, valist);
#endif
    }

    return result;
}

WEAK code_t hal_log_stream(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, stream_t *stream, va_list valist) {
    if (stream->can_read(stream)) {
        char *p = NULL;
        // TODO: do we need pos/len args for this? or always assume we want to write from current pos to end?
        try_fail(stream->seek(stream, STREAM_CHANNEL_ALL, stream->get_pos(stream, STREAM_CHANNEL_READ), (void**)&p));
        if (p != NULL) {
            return hal_log_write(log, config, severity, code, p, valist);
        } else {
            return error(CODE_STREAM_NOT_READABLE, "log_write: failed to read from stream");
        }
    } else {
        return error(CODE_STREAM_NOT_READABLE, "log_write: stream is not readable");
    }
}





/********* LOG_WRITER *********/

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

    ansi_log_init(&__ansi_log_def, &def_log, false, false, LOG_DEBUG, CODE_SUCCESS);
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

code_t log_writer_flush(log_writer_t *self, log_severity_t severity, code_t code) {
    try_fail(hal_log_stream(self, self->config, severity, code, self->stream, valist_empty));
    if (self->stream->can_seek(self->stream, STREAM_CHANNEL_ANY)) {
        try_fail(self->stream->seek(self->stream, STREAM_CHANNEL_ALL, 0, NULL));
    }
    return CODE_SUCCESS;
}

void log_write(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    if (!__is_initialized) {
        return;
    }

    if (log == NULL) {
        log = &def_log;
    }

    if (config == NULL) {
        config = log->config;
        if (config == NULL) {
            config = &def_log_config;
        }
    }
    
    if (config->threshold == LOG_NONE || severity < config->threshold) {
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
    ansi_log_reset(&__ansi_log_def); // resets strean to beginning
    ansi_log_style_begin(&__ansi_log_def, style->mode, style->fg_color, style->bg_color);
    
    stream_write_strn(stream, style->buf, sizeof(style->buf), false);
    stream_write_str(stream, log_get_severity_tag(severity), false);
    stream_write_str(stream, ": ", false);
    stream_write_str(stream, msg, false);

    int remaining = stream_remaining(stream, STREAM_CHANNEL_WRITE);
    // TODO: if stream runs out of length, style may not be properly reverted
    // and bleed into the next log line. need to either chunk the message or
    // ensure that the style is properly reverted at the end of the message
    ansi_log_style_end(&__ansi_log_def);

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

    // TODO: should atomic ops be used here? or leave that to the hal layer?
#if CAPS(CORE, ATOMIC)
    atomic_op_t *op = atomic_transient_begin();
#endif
    if_not_try (hal_log_stream(log, config, severity, code, stream, valist)) {
        hal_log_write(log, config, severity, code, msg, valist);
    }
#if CAPS(CORE, ATOMIC)
    if (op != NULL) {
        atomic_transient_end(op);
    }
#endif

    __ansi_style_dispose(style);

    // if (stream->can_read(stream)) {
    //     char *p = NULL;
    //     stream->seek(stream, STREAM_CHANNEL_READ, 0, (void**)&p);
    //     if (p != NULL) {
    //         // printf(p);
    //         hal_log_writef(log, config, severity, code, p, valist);
    //     } else {
    //         error(CODE_STREAM_NOT_READABLE, "log_write: failed to read from stream");
    //         hal_log_writef(log, config, severity, code, msg, valist);
    //     }
    // } else {
    //     error(CODE_STREAM_NOT_READABLE, "log_write: stream is not readable");
    //     hal_log_writef(log, config, severity, code, msg, valist);
    // }

    // char *end = __def_log_buffer + sizeof(__def_log_buffer);
    // char *p = memccpy(__def_log_buffer, style->buf, 0, sizeof(__def_log_buffer) - 1);
    // // char *p = memccpy(__def_log_buffer, log_get_severity_style(severity), 0, sizeof(__def_log_buffer) - 1);
    // // p = memccpy(p - 1, ansi_style_get_severity_fg_color(severity), 0, end - p);
    // // p = memccpy(p - 1, ANSI_GRAPHICS_END, 0, end - p);
    // p = memccpy(p - 1, log_get_severity_tag(severity), 0, end - p);
    // p = memccpy(p - 1, ": ", 0, end - p);
    // p = memccpy(p - 1, msg, 0, end - p);
    // p = memccpy(p - 1, ANSI_ESCAPE ANSI_CSI ANSI_RESET ANSI_GRAPHICS_END, 0, end - p);
    // p = memccpy(p - 1, "\n", 0, end - p);
    // hal_log_writef(log, config, severity, code, __def_log_buffer, valist);

    // va_end(valist);
}


const char *__markdown_escape_chars = "\\`*_{}[]()<>/#+-.!|%";

void log_markdown(log_writer_t *log, log_severity_t severity, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_markdownv(log, severity, code, msg, valist);
    va_end(valist);
}

void log_markdownv(log_writer_t *log, log_severity_t severity, code_t code, char *msg, va_list valist) {
    len_t max = 0;
    if (log == NULL) {
        log = &def_log;
    }

    if (log->stream->can_seek(log->stream, STREAM_CHANNEL_WRITE)) {
        max = log->stream->get_size(log->stream, STREAM_CHANNEL_WRITE);
    } else {
        max = LOG_DEF_BUFFER_SIZE;
    }

    len_t n = 0;

    const char *p = msg;
    char in = '\0';
    char out = '\0';
    bool escape_next = false;
    uint8_t hlvl_open = 0;
    uint8_t hlvl_close = 0;
    const char *heading_start = NULL;
    uint8_t slvl_open = 0;
    uint8_t slvl_close = 0;
    const char *style_start = NULL;
    uint8_t stlvl_open = 0;
    uint8_t stlvl_close = 0;
    const char *strike_start = NULL;
    uint8_t clvl_open = 0;
    uint8_t clvl_close = 0;
    const char *code_start = NULL;
    uint8_t bqlvl = 0;
    const char *open_tag_start = NULL;
    const char *open_tag_end = NULL;
    const char *close_tag_start = NULL;
    const char *close_tag_end = NULL;
    bool tag_terminated = false;
    const char *link_text_start = NULL;
    const char *link_text_end = NULL;
    const char *link_url_start = NULL;
    const char *link_url_end = NULL;
    const char *content_start = NULL;

    ansi_log_t *ansi = &__ansi_log_def;
    
    npf_bufputc_ctx_t bufputc_ctx;
    npf_cnt_putc_ctx_t cntputc_ctx;

    npf_begin_stream(&bufputc_ctx, &cntputc_ctx, log->stream, max);

    while (p != NULL && *p != '\0' && n < max) {
        in = *p;

        if (escape_next) {
            char *esc_char = memchr(__markdown_escape_chars, in, strlen(__markdown_escape_chars));

            if (esc_char == NULL) {
                // TODO: error here? or just ignore? or print a literal?
                out = '\\';
            } else {
                out = *esc_char;
            }
        } else {

            // STYLE BLOCK (ITALIC, BOLD, BOLD+ITALIC)
            if (in == '*') {
                if (slvl_open > 0 && content_start != NULL) {
                    slvl_close++;
                } else {
                    slvl_open++;
                    if (style_start == NULL) {
                        style_start = p;
                    }
                }
            } else if (slvl_close > 0) {
                if (slvl_close != slvl_open) {
                    // syntax error... use slvl_open?
                    slvl_close = slvl_open;
                }
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = style_start + slvl_open;
                }

                const char *content_end = p - slvl_close;
                len_t content_len = content_end - content_start;
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    memccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';

                    if (slvl_open == 1) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_ITALIC, NULL, NULL);
                    } else if (slvl_open == 2) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                    } else {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, NULL, NULL);
                    }
                }
                style_start = NULL;
                content_start = NULL;
                slvl_open = 0;
                slvl_close = 0;
            } else if (slvl_open > 0) {
                if (content_start == NULL) {
                    content_start = p;
                }

            // HEADLINE BLOCK (H1, H2, H3)
            } else if (in == '#') {
                if (hlvl_open > 0 && content_start != NULL) {
                    hlvl_close++;
                } else {
                    hlvl_open++;
                    if (heading_start == NULL) {
                        heading_start = p;
                    }
                }
            } else if (hlvl_close > 0) {
                if (hlvl_close != hlvl_open) {
                    // syntax error... use hlvl_open?
                    hlvl_close = hlvl_open;
                }
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = heading_start + hlvl_open;
                }

                const char *content_end = p - hlvl_close;
                len_t content_len = content_end - content_start;
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    memccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';

                    // TODO: heading styles? bold/underline text with special fg/bg colors
                    // and prefix/suffix chars to make them stand out? maybe line breaks
                    // before and/or after?
                    if (hlvl_open == 1) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                    } else if (hlvl_open == 2) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
                    } else {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
                    }
                }
                heading_start = NULL;
                content_start = NULL;
                hlvl_open = 0;
                hlvl_close = 0;
            } else if (hlvl_open > 0) {
                if (content_start == NULL) {
                    content_start = p;
                }

            // } else if (in == '#') {
            //     if (hlvl_open > 0 && content_start != NULL) {
            //         hlvl_close++;
            //     } else {
            //         hlvl_open++;
            //         if (heading_start == NULL) {
            //             heading_start = p;
            //         }
            //     }
            // } else if (hlvl_open > 0) {
            //     if (content_start == NULL) {
            //         content_start = p;
            //     }
            // } else if (hlvl_close > 0) {
            //     if (hlvl_close != hlvl_open) {
            //         // syntax error... use slvl_open?
            //         hlvl_close = hlvl_open;
            //     }
            //     if (content_start == NULL) {
            //         // error... somehow missed the content start?
            //         content_start = heading_start + hlvl_open;
            //     }

            //     const char *content_end = (p - (hlvl_close - 1));
            //     len_t content_len = content_end - content_start;
            //     if (content_len > 0) {
            //         char content_buf[content_len + 1];
            //         memccpy(content_buf, content_start, 0, content_len);
            //         content_buf[content_len] = '\0';

            //         // TODO: heading styles? bold/underline text with special fg/bg colors
            //         // and prefix/suffix chars to make them stand out? maybe line breaks
            //         // before and/or after?
            //         if (hlvl_open == 1) {
            //             ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
            //         } else if (hlvl_open == 2) {
            //             ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
            //         } else {
            //             ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
            //         }
            //     }
            //     heading_start = NULL;
            //     content_start = NULL;
            //     hlvl_open = 0;
            //     hlvl_close = 0;

            // STRIKETHROUGH BLOCK (strike, underline, double underline)
            } else if (in == '~') {
                if (stlvl_open > 0) {
                    stlvl_close++;

                    if (stlvl_close == stlvl_open) {
                        len_t content_len = (p - stlvl_close) - (strike_start + stlvl_open);
                        if (content_len > 0) {
                            char content_buf[content_len];
                            memccpy(content_buf, strike_start, 0, content_len);

                            // TODO: use this syntax for underline/strikethrough?
                            if (stlvl_open == 1) {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                            } else if (stlvl_open == 2) {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_STRIKE, NULL, NULL);
                            } else {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_DOUBLE_UNDERLINE, NULL, NULL);
                            }
                        }
                        strike_start = NULL;
                        stlvl_open = 0;
                        stlvl_close = 0;
                    }
                } else {
                    stlvl_open++;
                    if (strike_start == NULL) {
                        strike_start = p;
                    }
                }

            // CODE BLOCK
            } else if (in == '`') {
                if (clvl_open > 0) {
                    clvl_close++;

                    if (clvl_close == clvl_open) {
                        len_t content_len = (p - clvl_close) - (code_start + clvl_open);
                        if (content_len > 0) {
                            char content_buf[content_len];
                            memccpy(content_buf, code_start, 0, content_len);

                            if (clvl_open == 1) {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_ITALIC, NULL, NULL);
                            } else if (clvl_open == 2) {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                            } else {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, NULL, NULL);
                            }
                        }
                        code_start = NULL;
                        clvl_open = 0;
                        clvl_close = 0;
                    }
                } else {
                    clvl_open++;
                    if (code_start == NULL) {
                        code_start = p;
                    }
                }

            // LINK TEXT
            } else if (in == '[') {
                if (link_text_start != NULL) {
                    // TODO: does [[ anything ]] mean anything?
                    link_text_start = p;
                } else {
                    link_text_start = p;
                }
            } else if (in == ']') {
                if (link_text_start != NULL) {
                    // TODO: link text... use for underline?
                    link_text_end = p;

                    len_t content_len = (link_text_end - 1) - (link_text_start + 1);
                    if (content_len > 0) {
                        char content_buf[content_len];
                        memccpy(content_buf, link_text_start, 0, content_len);
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                    }
                    link_text_start = NULL;
                    link_text_end = NULL;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            // LINK URL
            } else if (in == '(') {
                if (link_url_start != NULL) {
                    // TODO: does [[ anything ]] mean anything?
                    link_url_start = p;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            } else if (in == ')') {
                if (link_url_start != NULL) {
                    // TODO: link text... use for underline?
                    link_url_end = p;

                    len_t content_len = (link_url_end - 1) - (link_url_start + 1);
                    if (content_len > 0) {
                        char tag_content_buf[content_len];
                        memccpy(tag_content_buf, link_url_start, 0, content_len);
                        log->stream->write_byte(log->stream, "(");
                        ansi_log_style_print(ansi, tag_content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                        log->stream->write_byte(log->stream, ")");
                    }
                    link_url_start = NULL;
                    link_url_end = NULL;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }

            // HTML TAGS
            } else if (in == '/') {
                if (close_tag_start != NULL) {
                    if (close_tag_start == p - 1) {
                        // tag is properly closed
                        tag_terminated = true;
                    } else {
                        // tag is not properly closed
                    }
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            } else if (in == '<') {
                if (open_tag_start == NULL) {
                    open_tag_start = p;
                } else {
                    close_tag_start = p;
                }
            } else if (in == '>') {
                if (close_tag_start != NULL) {
                    // close of end tag, can now process the tag
                    close_tag_end = p;

                    char open_tag[(open_tag_start + 1) - (open_tag_end - 1)];
                    memccpy(open_tag, open_tag_start, 0, open_tag_start - open_tag_end);
                    char close_tag[(close_tag_start + tag_terminated + 1) - (close_tag_end - 1)];
                    memccpy(close_tag, close_tag_start, 0, close_tag_start - close_tag_end);
                    uint8_t tag_len = strnlen(open_tag, sizeof(open_tag));

                    if (strncmp(open_tag, close_tag, sizeof(open_tag)) == 0) {
                        // open/close tags agree, process tag contents
                        len_t tag_content_len = close_tag_start - open_tag_end;
                        if (tag_content_len > 0) {
                            char tag_content_buf[tag_content_len];
                            memccpy(tag_content_buf, open_tag_end, 0, tag_content_len);

                            if (strncmp(open_tag, "code", tag_len) == 0) {
                                // TODO: code blocks?
                            } else if (strncmp(open_tag, "b", tag_len) == 0) {
                                ansi_log_style_print(ansi, tag_content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                            } else if (strncmp(open_tag, "u", tag_len) == 0) {
                                ansi_log_style_print(ansi, tag_content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                            } else {
                                // TODO: error here? or just ignore? or print a literal?
                                try(log->stream->write(log->stream, tag_content_buf, tag_content_len));
                            }
                        } else {
                            // empty tag, ignore? warn?
                        }
                    } else {
                        // open/close tags do not agree, error, or multi-tag support?...
                    }

                    open_tag_start = NULL;
                    open_tag_end = NULL;
                    close_tag_start = NULL;
                    close_tag_end = NULL;
                    tag_terminated = false;
                } else if (open_tag_start != NULL) {
                    open_tag_end = p;
                } else {
                    // TODO: blockquote??
                    // TODO: error here? or just ignore? or print a literal?
                    bqlvl++;
                    out = in;
                }
            }

            if (in == '\\') {
                if (escape_next) {
                    out = '\\';
                } else {
                    escape_next = true;
                }
            } else if (in == '%') {
                const char *end = npf_format_cnt(&bufputc_ctx, &cntputc_ctx, p, valist);
                if (p == end) {
                    // failed to format, just print the char
                    error(CODE_FORMAT_ERROR, "log_markdown: failed to format string variable at %p", p);
                } else {
                    n += (end - p);
                    p = end;
                    continue;
                }
            } else {
                if (heading_start == NULL && style_start == NULL && strike_start == NULL && code_start == NULL && link_text_start == NULL && link_url_start == NULL) {
                    out = in;
                } else {
                    // don't print yet if were in a style block of some sort
                    // wait until the close tag and determine the style first
                }
            }
        }

        if (out != '\0') {
            try(log->stream->write_byte(log->stream, &out));
            out = '\0';
        }
        n++;
        p++;
    }

    if (stream_write_str(log->stream, "\n", true) == CODE_STREAM_NOT_WRITABLE) {
        if (log->stream->can_seek(log->stream, STREAM_CHANNEL_WRITE)) {
            // if it's a seekable stream, we can just seek back 2 bytes to overwrite the last char
            log->stream->seek(log->stream, STREAM_CHANNEL_WRITE, log->stream->get_pos(log->stream, STREAM_CHANNEL_WRITE) - 2, NULL);
            stream_write_str(log->stream, "\n", true);
        } else {
            // going to end up truncating the message and missing a newline...
            // warn(CODE_STREAM_NOT_SEEKABLE, "log_write: failed to seek to beginning of stream");
        }
    }

    // TODO: should atomic ops be used here? or leave that to the hal layer?
#if CAPS(CORE, ATOMIC)
    atomic_op_t *op = atomic_transient_begin();
#endif
    if_not_try (hal_log_stream(log, log->config, severity, code, log->stream, valist_empty)) {
        hal_log_write(log, log->config, severity, code, msg, valist_empty);
    }
#if CAPS(CORE, ATOMIC)
    if (op != NULL) {
        atomic_transient_end(op);
    }
#endif
}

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