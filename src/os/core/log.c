
#include "t3/cli.h"
#include "t3/core/log.h"
#include "t3/atomic.h"
#include "t3/core/bin.h"
#include "t3/containers/pool.h"
#include <assert.h>
#include <stdarg.h>



#if OS_CAPS(CORE_LOG)


typedef enum {
    LOG_WRITER_STATUS_IDLE,
    LOG_WRITER_STATUS_WRITING,
    LOG_WRITER_STATUS_FLUSHING,
    LOG_WRITER_STATUS_ERROR
} log_writer_status_t;

typedef struct __log_writer_state {
    log_writer_status_t status;
    queue_t queue;
} log_writer_state_t;

typedef struct {
    log_severity_t severity;
    code_t code;
    char *msg;
    va_list valist;
} log_entry_t;


static const char LOG_TAG_DEBUG[] = "[DEBUG]";
static const char LOG_TAG_VERBOSE[] = "[VERBOSE]";
static const char LOG_TAG_INFO[] = "[INFO]";
static const char LOG_TAG_WARN[] = "[WARN]";
static const char LOG_TAG_ERROR[] = "[ERROR]";
static const char LOG_TAG_FATAL[] = "[FATAL]";
static const char LOG_TAG_UNKNOWN[] = "[UNKNOWN]";
static const char LOG_TAG_NONE[] = "";
#define LOG_TAG_MAX sizeof(LOG_TAG_VERBOSE)



/******** LOG_WRITER *********/

#define LOG_DEF_BUFFER_SIZE 512
#define LOG_INDENT_CHARS "    "
#define LOG_MAX_INDENT 24

static pool_t __log_entry_pool;

const int INDENT_SIZE = sizeof(LOG_INDENT_CHARS) - 1;

// TODO: stream implementation to read/write log from streams

static char __def_log_buffer[LOG_DEF_BUFFER_SIZE];
static blob_t __def_log_blob;
static cli_writer_t __def_cli;
static stream_t __def_log_stream;
// static ansi_log_t __ansi_log_def;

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
static log_writer_state_t __def_log_state;
log_writer_t def_log = { 
    .config = &def_log_config,
    .stream = &__def_log_stream,
    .state = &__def_log_state
};


#ifndef LOG_TAG_ANSI_STYLE
#define LOG_TAG_ANSI_STYLE (ANSI_STYLE_BOLD ANSI_STYLE_ITALIC)
#endif
#ifndef LOG_TAG_ANSI_FG
#define LOG_TAG_ANSI_FG (ANSI_FG_CYAN)
#endif
#ifndef LOG_TAG_ANSI_BG
#define LOG_TAG_ANSI_BG (ANSI_BG_DEFAULT)
#endif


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
    } else if (severity == LOG_FATAL) {
        return LOG_TAG_FATAL;
    } else if (severity == LOG_NONE) {
        return LOG_TAG_NONE;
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
    } else if (severity == LOG_FATAL) {
        return ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE;
    } else if (severity == LOG_NONE) {
        return ANSI_STYLE_NONE;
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
    } else if (severity == LOG_NONE) {
        return ANSI_FG_DEFAULT;
    } else {
        return ANSI_FG_DEFAULT;
    }
}

const char *ansi_style_get_severity_bg_color(log_severity_t severity) {
    return ANSI_BG_DEFAULT;
}

ansi_style_t *log_get_severity_ansi_style(log_severity_t severity) {
    ansi_style_t *style = ansi_style_take();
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

static code_t __log_writer_flush(stream_t *stream) {
    log_writer_t *log = stream->impl;

#if CAPS(CORE, ATOMIC)
    atomic_op_t *op = atomic_transient_begin();
#endif
    try_fail(hal_log_stream(log, log->config, LOG_NONE, CODE_SUCCESS, stream, valist_empty));
    if (stream->can_seek(stream, STREAM_CHANNEL_ANY)) {
        try_fail(stream->seek(stream, STREAM_CHANNEL_ALL, 0, NULL));
    }
#if CAPS(CORE, ATOMIC)
    if (op != NULL) {
        atomic_transient_end(op);
    }
#endif
    return CODE_SUCCESS;
}


static log_writer_t *__log_writer_init(log_writer_t *log, log_writer_state_t *state, log_writer_create_args_t *args) {
    if (log->config == NULL) {
        log->config = mem->alloc0(sizeof(log_config_t));
    }
    
    if (state == NULL) {
        state = mem->alloc0(sizeof(log_writer_state_t));
    }
    state->status = LOG_WRITER_STATUS_IDLE;
    queue_create_args_t queue_args = QUEUE_CREATE_ARGS_DEF();
    log_config_t queue_log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    queue_log_config.threshold = LOG_NONE;
    queue_args.log_config = &queue_log_config;
    queue_init(&state->queue, &queue_args);

    log->config->threshold = args->threshold;
    log->config->prefix = NULL;
    log->config->indent = 0;
    log->config->log_counter = 0;
    log->config->panic_on_fatal = args->panic_on_fatal;
    log->config->print_severity = args->print_severity;
    log->config->print_tag = args->print_tag;
    log->config->tag = args->tag;
    log->config->prefix = args->prefix;

    log->cli = args->cli;

    if (log->cli != NULL) {
        log->stream = log->cli->stream;
    }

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
    if (log->config->clock == NULL) {
        log->config->clock = stopwatch_create(TIME_PREC_US, true);
    }
#endif

    hal_log_writer_init(log);

    return log;
}

void log_writer_init(log_writer_t *log, log_writer_create_args_t *args) {
    __log_writer_init(log, NULL, args);
}

static void __init_def_log() {
    log_config_t queue_log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    queue_log_config.threshold = LOG_NONE;
    pool_create_args_t pool_args = POOL_CREATE_ARGS_DEF();
    debug_name_set(&pool_args, "log_entry_pool");
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(log_entry_t) };
    pool_args.item_init = (container_item_init_t){ .prealloc = true };
    pool_init(&__log_entry_pool, &pool_args);

    blob_init(&__def_log_blob, __def_log_buffer, sizeof(__def_log_buffer), false);
    bin_stream_init_blob(&__def_log_stream, &__def_log_blob, NULL, DATABOUNDS_ERROR);
    __def_log_stream.impl = &def_log;
    __def_log_stream.flush = __log_writer_flush;

    cli_writer_init_args_t args = CLI_WRITER_INIT_ARGS();
    args.auto_flush = false;
    args.auto_newline = false;
    args.auto_terminate = false;
    cli_writer_init(&__def_cli, &__def_log_stream, &args);

    log_writer_create_args_t def_args = LOG_WRITER_CREATE_ARGS_DEF();
    def_args.cli = &__def_cli;
    def_args.use_shared_buffer = true;
    __log_writer_init(&def_log, &__def_log_state, &def_args);
}

__initializer__(logging,
    __initialize__(atomic_ops);
    __initialize__(cli);
    __initialize__(hal_logging);
    __init_def_log();
)

code_t log_writer_flush(log_writer_t *self, log_config_t *config, log_severity_t severity, code_t code) {
    #if CAPS(CORE, ATOMIC)
    atomic_op_t *op = atomic_transient_begin();
#endif
    try_fail(hal_log_stream(self, config, severity, code, self->stream, valist_empty));
    if (self->stream->can_seek(self->stream, STREAM_CHANNEL_ANY)) {
        try_fail(self->stream->seek(self->stream, STREAM_CHANNEL_ALL, 0, NULL));
    }
#if CAPS(CORE, ATOMIC)
    if (op != NULL) {
        atomic_transient_end(op);
    }
#endif
    return CODE_SUCCESS;
}

static bool __log_should_write(log_writer_t **log, log_config_t **config, log_severity_t severity) {
    if (!__is_initialized) {
        return false;
    }

    if (*log == NULL) {
        *log = &def_log;
    }

    if (*config == NULL) {
        *config = (*log)->config;
        if (*config == NULL) {
            *config = &def_log_config;
        }
    }
    
    if ((*config)->threshold == LOG_NONE || severity < (*config)->threshold) {
        return false;
    }

    return true;
}

static ansi_style_t *__log_write_begin(log_writer_t *log, log_config_t *config, stream_t *stream, 
    log_severity_t severity, code_t code) {
    ansi_style_t *style = log_get_severity_ansi_style(severity);
    ansi_log_reset(&__def_cli.ansi); // resets strean to beginning
    ansi_log_style_begin(&__def_cli.ansi, style->mode, style->fg_color, style->bg_color);
    
    stream_write_strn(stream, style->buf, sizeof(style->buf), false);
    if (config->prefix != NULL) {
        stream_write_str(stream, config->prefix, false);
    }
    if (config->print_severity) {
        stream_write_str(stream, log_get_severity_tag(severity), false);
    }
    if (config->print_tag && config->tag != NULL) {
        ansi_log_style_print(&__def_cli.ansi, config->tag, LOG_TAG_ANSI_STYLE, LOG_TAG_ANSI_FG, LOG_TAG_ANSI_BG);
    }
    stream_write_str(stream, ": ", false);
    return style;
}

static void __log_write_end(log_writer_t *log, log_config_t *config, stream_t *stream, 
    ansi_style_t *style, log_severity_t severity, code_t code, char *format, va_list valist) {
    int remaining = stream_remaining(stream, STREAM_CHANNEL_WRITE);
    // TODO: if stream runs out of length, style may not be properly reverted
    // and bleed into the next log line. need to either chunk the message or
    // ensure that the style is properly reverted at the end of the message
    ansi_log_style_end(&__def_cli.ansi);

    if (log->cli != NULL) {
        cli_newline(log->cli, true);
    } else {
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
    }

    log->state->status = LOG_WRITER_STATUS_FLUSHING;
#if CAPS(CORE, ATOMIC)
        atomic_op_t *op = atomic_transient_begin();
#endif
    if_try(hal_log_stream(log, config, severity, code, stream, valist)) {
        if (stream->can_seek(stream, STREAM_CHANNEL_ANY)) {
            try(stream->seek(stream, STREAM_CHANNEL_ALL, 0, NULL));
        }
    } else {
        hal_log_write(log, config, severity, code, format, valist);
    }
#if CAPS(CORE, ATOMIC)
        if (op != NULL) {
            atomic_transient_end(op);
        }
#endif
    ansi_style_dispose(style);
}

void log_write(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    if (!__log_should_write(&log, &config, severity)) {
        return;
    }

    if (log->state->status == LOG_WRITER_STATUS_ERROR) {
#if DEBUG
        panic("log_write: log writer is already in an error state");
#endif
        return;
    } else if (log->state->status != LOG_WRITER_STATUS_IDLE) {
        log_entry_t *entry = pool_take(&__log_entry_pool);
        entry->severity = severity;
        entry->code = code;
        entry->msg = msg;
        entry->valist = valist;
        queue_enqueue(&log->state->queue, entry);
        return;
    } else {
        log->state->status = LOG_WRITER_STATUS_WRITING;
    }

    stream_t *stream = log->cli != NULL ? log->cli->stream : (log->stream != NULL ? log->stream : NULL);

    if (stream != NULL) {
        // TODO: make line breaks configurable?
        // TODO: use macros for log calls to allow including file and line number, optional line breaks, etc.
        // would eliminate the need for this buffer copying simply to add a line break char
        // TODO: make ansi color/style configurable/optional

        // TODO: handle oversized message better... break into chunks and stitch them together
        // ensuring that the end style and newline are written at the end of the last chunk
        // int max = -1;
        // if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        //     max = stream->get_len(stream, STREAM_CHANNEL_WRITE);
        // } else {
        //     max = LOG_DEF_BUFFER_SIZE;
        // }

        ansi_style_t *style = __log_write_begin(log, config, stream, severity, code);

        stream_write_str(stream, msg, false);

        __log_write_end(log, config, stream, style, severity, code, msg, valist);
    } else {
        // fallback to a static default buffer if no cli or stream is available on the log_writer
        ansi_style_t *style = log_get_severity_ansi_style(severity);
        char *end = __def_log_buffer + sizeof(__def_log_buffer);
        char *p = memccpy(__def_log_buffer, style->buf, 0, sizeof(__def_log_buffer) - 1);
        if (config->prefix != NULL) {
            p = memccpy(p - 1, config->prefix, 0, end - p);
        }
        if (config->print_severity) {
            p = memccpy(p - 1, log_get_severity_tag(severity), 0, end - p);
        }
        if (config->print_tag && config->tag != NULL) {
            ansi_style_t *tag_style = ansi_style_take();
            ansi_style_set(tag_style, LOG_TAG_ANSI_STYLE, LOG_TAG_ANSI_FG, LOG_TAG_ANSI_BG);
            p = memccpy(p - 1, style->buf, 0, sizeof(__def_log_buffer) - 1);
            p = memccpy(p - 1, config->tag, 0, end - p);
            ansi_style_revert(tag_style, style);
            p = memccpy(p - 1, tag_style, 0, sizeof(__def_log_buffer) - 1);
            ansi_style_dispose(tag_style);
        }
        p = memccpy(p - 1, ": ", 0, end - p);
        p = memccpy(p - 1, msg, 0, end - p);
        p = memccpy(p - 1, ANSI_ESCAPE ANSI_CSI ANSI_RESET ANSI_GRAPHICS_END, 0, end - p);
        p = memccpy(p - 1, "\n", 0, end - p);

        // TODO: should atomic ops be used here? or leave that to the hal layer?
#if CAPS(CORE, ATOMIC)
        atomic_op_t *op = atomic_transient_begin();
#endif
        hal_log_write(log, config, severity, code, __def_log_buffer, valist);
#if CAPS(CORE, ATOMIC)
        if (op != NULL) {
            atomic_transient_end(op);
        }
#endif
        ansi_style_dispose(style);
    }

    log->state->status = LOG_WRITER_STATUS_IDLE;

    if (log->state->queue.count > 0) {
        log_entry_t *entry = queue_dequeue(&log->state->queue);
        if (entry != NULL) {
            log_write(log, config, entry->severity, entry->code, entry->msg, entry->valist);
            pool_return(&__log_entry_pool, entry);
        } else {
            error(CODE_COLLECTION_EMPTY, "log_write: failed to dequeue log entry, count > 0 but entry is NULL");
        }
    }
}

void log_markdown(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_markdownv(log, config, severity, code, msg, valist);
    va_end(valist);
}

void log_markdownv(log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    if (!__log_should_write(&log, &config, severity)) {
        return;
    }

    if (log->cli == NULL) {
        error(CODE_INVALID_PARAM, "log_markdown: log writer does not have a markdown writer");
        return;
    }

    stream_t *stream = log->cli != NULL ? log->cli->stream : (log->stream != NULL ? log->stream : NULL);

    if (stream != NULL) {
        ansi_style_t *style = __log_write_begin(log, config, stream, severity, code);

        md_writev(&log->cli->md, msg, valist);

        __log_write_end(log, config, stream, style, severity, code, msg, valist);
    } else {
        error(CODE_NULL_REF, "log_markdown: stream is NULL");
    }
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


void log_header(log_config_t *config, cli_heading_t *heading, char *format, va_list valist) {
    cli_heading(def_log.cli, heading, true, format, valist);
}

void log_header1(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(config, &cli_heading1, msg, valist);
    va_end(valist);
}

void header1(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(&def_log_config, &cli_heading1, msg, valist);
    va_end(valist);
}

void log_header2(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(config, &cli_heading2, msg, valist);
    va_end(valist);
}

void header2(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(&def_log_config, &cli_heading2, msg, valist);
    va_end(valist);
}

void log_header3(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(config, &cli_heading3, msg, valist);
    va_end(valist);
}

void header3(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_header(&def_log_config, &cli_heading3, msg, valist);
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