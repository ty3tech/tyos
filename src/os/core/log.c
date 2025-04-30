
#include "t3/cli.h"
#include "t3/core/log.h"
#include "t3/atomic.h"
#include "t3/core/bin.h"
#include "t3/containers/pool.h"
#include <assert.h>
#include <stdarg.h>



#if OS_CAPS(CORE_LOG)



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
#define LOG_MAX_PREFIX_LEN 64

#if OS_CAPS(CORE_ATOMIC)
static atomic_op_t *__global_log_mutex = NULL;
#endif

static pool_t __log_entry_pool;

const int INDENT_SIZE = sizeof(LOG_INDENT_CHARS) - 1;

// TODO: stream implementation to read/write log from streams

static char __def_log_buffer[LOG_DEF_BUFFER_SIZE];
static blob_t __def_log_blob;

#if OS_CAPS(CORE_CLI)
static cli_writer_t __def_log_cli;
#endif
#if OS_CAPS_OR(CORE_CLI, CORE_STREAM)
static stream_t __def_log_stream;
#endif
#if CFG_LOG_QUEUE_ENABLED
static queue_t __def_log_queue;
#endif
// static ansi_log_t __ansi_log_def;

log_config_t def_log_config = {
    .threshold = DEF_LOG_SEVERITY, 
    .panic_on_fatal = true, 
    // .clock = NULL, 
    .print_timestamp = false,
    .indent = 0,
    .log_counter = 0,
// #if OS_CAPS(CORE_EVENTS)
//     .on_before_write = {0},
//     .on_write = {0},
// #endif
    .prefix = NULL
};

typedef struct {
#if OS_CAPS(CORE_CLI)
    icli_log_writer_t base;
#elif OS_CAPS(CORE_STREAM)
    istream_log_writer_t base;
#else
    ibuf_log_writer_t base;
#endif
    log_entry_t entry;
    bool has_stream;
    bool has_cli;
} hal_log_writer_t;

static hal_log_writer_t __def_log = { 
    .base = {
#if OS_CAPS(CORE_CLI)
        .cli = &__def_log_cli,
        .base = {
            .stream = &__def_log_stream,
            .base = {
                .write = log_write,
                .writev = log_writev,
                .config = LOG_CONFIG(),
                .type = LOG_WRITER_TYPE_CLI,
                .state = NULL            
            }
        }
#elif OS_CAPS(CORE_STREAM)
        .stream = &__def_log_stream,
        .base = {
            .write = log_write,
            .writev = log_writev,
            .config = LOG_CONFIG(),
            .type = LOG_WRITER_TYPE_STREAM,
            .state = NULL            
        }
#else
        .buf = NULL,
        .base = {
            .write = log_write,
            .writev = log_writev,
            .config = LOG_CONFIG(),
            .type = LOG_WRITER_TYPE_BUF,
            .state = NULL
        }
#endif
    }
};

ilog_writer_t *def_log() {
#if OS_CAPS(CORE_CLI)
    // LOG_WRITER_TYPE_CLI
    return &__def_log.base.base.base;
#elif OS_CAPS(CORE_STREAM)
    // LOG_WRITER_TYPE_STREAM
    return &__def_log.base.base;
#else
    // LOG_WRITER_TYPE_BUF
    return &__def_log.base.base;
#endif
}

stream_t *def_log_stream() {
#if OS_CAPS_OR(CORE_CLI, CORE_STREAM)
    return &__def_log_stream;
#else
    return NULL;
#endif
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
    } else if (severity == LOG_FATAL) {
        return LOG_TAG_FATAL;
    } else if (severity == LOG_NONE) {
        return LOG_TAG_NONE;
    } else {
        return LOG_TAG_UNKNOWN;
    }
}


#if OS_CAPS(CORE_CLI)

#ifndef LOG_TAG_ANSI_STYLE
#define LOG_TAG_ANSI_STYLE (ANSI_STYLE_BOLD ANSI_STYLE_ITALIC)
#endif
#ifndef LOG_TAG_ANSI_FG
#define LOG_TAG_ANSI_FG (ANSI_FG_CYAN)
#endif
#ifndef LOG_TAG_ANSI_BG
#define LOG_TAG_ANSI_BG (ANSI_BG_DEFAULT)
#endif


#ifndef LOG_PREFIX_ANSI_STYLE
#define LOG_PREFIX_ANSI_STYLE (ANSI_STYLE_BOLD ANSI_STYLE_UNDERLINE)
#endif
#ifndef LOG_PREFIX_ANSI_FG
#define LOG_PREFIX_ANSI_FG (ANSI_FG_256(172))
#endif
#ifndef LOG_PREFIX_ANSI_BG
#define LOG_PREFIX_ANSI_BG (ANSI_BG_DEFAULT)
#endif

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
        return ANSI_FG_RGB(80, 80, 80);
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

    if (style == NULL) {
        error(CODE_RESOURCE_UNAVAILABLE, "failed to take ansi style from shared pool");
        return NULL;
    }
    ansi_style_set(style, ansi_style_get_severity_mode(severity), ansi_style_get_severity_fg_color(severity), NULL);
    return style;
}

#endif




/********* HAL_LOG_DEFAULTS *********/
WEAK void hal_log_writer_init(ilog_writer_t *log) {
}

WEAK code_t hal_log_write(ilog_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    // TODO: rewrite this to reflect the new log writer/stream system
    // i.e. tag, indent, severity, etc. should already be handled
    code_t result = CODE_UNHANDLED;
    static int len;
    const char *tag = log->config.prefix;
    // static time_base_t time;

    if (msg == NULL) {
        msg = "(empty msg)";
    }

    int pbuf = 0;
    char buf[LOG_DEF_BUFFER_SIZE];

    for (int i = 0; i < log->config.indent; i++) {
        sprintf(buf + pbuf, LOG_INDENT_CHARS);
        pbuf += INDENT_SIZE;
    }

    // if (tag == NULL) {
    //     tag = log_get_severity_tag(severity);
    //     len_t tag_len = strnlen(tag, 16);
    //     sprintf(buf + pbuf, "%s ", tag);
    //     pbuf += tag_len + 1;
    // } else {
    //     len_t tag_len = strnlen(tag, 16);
    //     sprintf(buf + pbuf, "[%s] ", tag);
    //     pbuf += tag_len + 3;
    // }

    
    // printf("[%s] %s\r\n", tag, log->write_buffer);
    
#if HAL_CAPS(TIME)
    // if (log->print_timestamp && log->clock != NULL) {
    //     printf("[%s](%i) %s\r\n", tag, log->clock->last_frame, log->write_buffer);
    // }
#endif

    if (VALIST_IS_EMPTY(valist)) {
        len = sprintf(buf + pbuf, "%s", msg);
    } else {
        len = vsprintf(buf + pbuf, msg, valist);
    }
    pbuf += len;
#if !CFG_PORT_LOG_ADD_NEWLINE
    // these are duplicated now in __log_stream_write_end
    // buf[pbuf++] = '\r';
    // buf[pbuf++] = '\n';
#endif
    buf[pbuf] = 0;

    if (severity == LOG_FATAL && config->panic_on_fatal) {
        // TODO: critical section
        if (VALIST_IS_EMPTY(valist)) {
            hal_sys_panic(code, buf);
        } else {
            hal_sys_panicv(code, buf, valist);
        }
        return CODE_PANIC;
    } else {
        // atomic operation now happens in the outer scope so we don't need to duplicate it here
        int written;
        if (VALIST_IS_EMPTY(valist)) {
            written = printf(buf);
        } else {
            written = vprintf(buf, valist);
        }
        if (written > 0) {
            result = CODE_SUCCESS;
        } else {
            result = error(CODE_ERROR, "log_write: failed to write to stream with error %d", written);
        }
    }

    return result;
}


#if OS_CAPS_OR(CORE_CLI, CORE_STREAM)

WEAK code_t hal_log_stream(ilog_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, stream_t *stream, va_list valist) {
    if (stream->can_read(stream)) {
        char *p = NULL;
        // TODO: do we need pos/len args for this? or always assume we want to write from current pos to end?
        try_fail(stream->seek(stream, STREAM_CHANNEL_READ, stream->get_pos(stream, STREAM_CHANNEL_READ), (void**)&p));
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

static code_t __hal_log_writer_flush(ilog_writer_t *log) {
    hal_log_writer_t *self = (hal_log_writer_t*)log;
#if CAPS(CORE, ATOMIC)
    atomic_op_t *op = atomic_transient_begin();
#endif
    try_fail(hal_log_stream(&self->base.base.base, &self->base.base.base.config, self->entry.severity, self->entry.code, self->base.cli->stream, valist_empty));
    if (self->base.cli->stream->can_seek(self->base.cli->stream, STREAM_CHANNEL_ANY)) {
        try_fail(self->base.cli->stream->seek(self->base.cli->stream, STREAM_CHANNEL_ALL, 0, NULL));
    }
#if CAPS(CORE, ATOMIC)
    if (op != NULL) {
        atomic_transient_end(op);
    }
#endif
    return CODE_SUCCESS;
}

static code_t __log_writer_flush(stream_t *stream) {
    hal_log_writer_t *self = stream->impl;
    __hal_log_writer_flush(def_log());
    return CODE_SUCCESS;
}

#endif


static void __log_writer_init(ilog_writer_t *log, void *state, log_config_t *config) {
    if (config == NULL) {
        config = &LOG_CONFIG();
    }
    
    // if (state == NULL) {
    //     state = mem->alloc0(sizeof(log_writer_state_t));
    // }
    log->status = LOG_WRITER_STATUS_IDLE;
    log->state = state;
    log->type = LOG_WRITER_TYPE_UNKNOWN;
    log->flush = NULL;
    log->write = NULL;
    log->writev = NULL;
    log->impl = NULL;

#if CFG_LOG_QUEUE_ENABLED
    queue_config_t queue_config = QUEUE_CONFIG();
    log_config_t queue_log_config = LOG_CONFIG();
    queue_log_config.threshold = LOG_NONE;
    queue_args.log_config = &queue_log_config;
    queue_init(&__def_log_queue, &queue_args);
#endif

    log->config = *config;
    // log->config.threshold = config->threshold;
    // log->config.prefix = NULL;
    // log->config.indent = 0;
    // log->config.log_counter = 0;
    // log->config.panic_on_fatal = config->panic_on_fatal;
    // log->config.print_severity = config->print_severity;
    // log->config.print_tag = config->print_tag;
    // log->config.tag = config->tag;
    // log->config.prefix = config->prefix;

#if OS_CAPS(CORE_TIME)
    log->config.print_timestamp = config->print_timestamp;
    // TODO: revisit if the log having a custom clock is useful 
    // log->config.clock = config->clock;
    // if (log->config.clock == NULL) {
    //     log->config.clock = stopwatch_create(TIME_PREC_US, true);
    // }
#endif
}

void log_writer_init(ilog_writer_t *log, log_config_t *config) {
    __log_writer_init(log, NULL, config);
}

static bool __logging_initialized = false;

static void __init_logging(void *args) {
    if (__logging_initialized) {
        return;
    }
    __logging_initialized = true;
    log_config_t queue_log_config = LOG_CONFIG();
    queue_log_config.threshold = LOG_NONE;
    pool_config_t pool_args = POOL_CONFIG();
    debug_name_set(&pool_args, "log_entry_pool");
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(log_entry_t) };
    pool_args.item_init = (container_item_init_t){ .prealloc = true };
    pool_init(&__log_entry_pool, &pool_args);

    ilog_writer_t *ilog = def_log();
    log_config_t def_config = LOG_CONFIG();
    // log_writer_create_args_t def_args = LOG_WRITER_CREATE_ARGS_DEF();
    // def_args.cli = &__def_cli;
    // def_args.use_shared_buffer = true;
    __log_writer_init(ilog, NULL, &def_config);
    ilog->impl = &__def_log;
    ilog->type = LOG_WRITER_TYPE_UNKNOWN;
    __def_log.has_stream = false;
    __def_log.has_cli = false;

    blob_init(&__def_log_blob, __def_log_buffer, sizeof(__def_log_buffer), false);
    
#if OS_CAPS_OR(CORE_CLI, CORE_STREAM)
    bin_stream_init_blob(&__def_log_stream, &__def_log_blob, NULL, DATABOUNDS_ERROR);
    __def_log_stream.impl = &__def_log;
    __def_log_stream.flush = __log_writer_flush;
    ilog->type = LOG_WRITER_TYPE_STREAM;
    __def_log.has_stream = true;
#endif

#if OS_CAPS(CORE_CLI)
    cli_writer_config_t args = CLI_WRITER_CONFIG();
    args.auto_flush = false;
    args.auto_newline = false;
    args.auto_terminate = false;
    cli_writer_init(&__def_log_cli, &__def_log_stream, &args);
    ilog->type = LOG_WRITER_TYPE_CLI;
    __def_log.has_cli = true;
#endif

#if !OS_CAPS_OR(CORE_CLI, CORE_STREAM)
    ilog->type = LOG_WRITER_TYPE_BUF;
    __def_log.base.buf = __def_log_blob.ibuf;
#endif
    
    // __def_log.base.base.base.write = log_write;
    // __def_log.base.base.base.writev = log_writev;
    // __def_log.base.base.base.flush = __hal_log_writer_flush;

    // if (log->cli != NULL) {
    //     __def_log.stream = __def_log.cli->stream;
    // }

    // if (log->stream == NULL) {
    //     if (args->use_shared_buffer) {
    //         log->stream = &__def_log_stream;
    //     } else {
    //         log->stream = bin_stream_create(LOG_DEF_BUFFER_SIZE, DATABOUNDS_ERROR, true);
    //     }
    // }
    
    hal_log_writer_init(ilog);
}

// STARTUP_TASK(__init_logging, PRIORITY_MAX - 2, NULL);
void init_logging() {
    __init_logging(NULL);
}

// code_t log_writer_flush(ilog_writer_t *self, log_config_t *config, log_severity_t severity, code_t code) {
//     #if CAPS(CORE, ATOMIC)
//     atomic_op_t *op = atomic_transient_begin();
// #endif
//     try_fail(hal_log_stream(self, config, severity, code, self->stream, valist_empty));
//     if (self->stream->can_seek(self->stream, STREAM_CHANNEL_ANY)) {
//         try_fail(self->stream->seek(self->stream, STREAM_CHANNEL_ALL, 0, NULL));
//     }
// #if CAPS(CORE, ATOMIC)
//     if (op != NULL) {
//         atomic_transient_end(op);
//     }
// #endif
//     return CODE_SUCCESS;
// }


#if OS_CAPS_OR(CORE_CLI, CORE_STREAM)

#if OS_CAPS(CORE_ANSI)
static ansi_style_t *
#else
static void
#endif
__log_stream_write_begin(ilog_writer_t *log, log_config_t *config, stream_t *stream, 
    log_severity_t severity, code_t code) {
#if OS_CAPS(CORE_ANSI)
    ansi_style_t *style = log_get_severity_ansi_style(severity);
    if (style == NULL) {
        return NULL;
    }
    ansi_log_t *ansi = log->type == LOG_WRITER_TYPE_CLI ? &((icli_log_writer_t*)log)->cli->ansi : &__def_log.base.cli->ansi;
    
    ansi_log_reset(ansi); // resets strean to beginning
    ansi_log_style_begin(ansi, style->mode, style->fg_color, style->bg_color);
    
    // this already happens in ansi_log_style_begin
    // stream_write_strn(stream, style->buf, sizeof(style->buf), false);
#endif

    if (config->format_entry_prefix != NULL) {
        str_t str = config->format_entry_prefix(config, severity, code);

        stream_write_strln(stream, str.text, str.len, LOG_MAX_PREFIX_LEN, false);

        if (str.was_allocated) {
            str_dispose(&str);
        }
    } else {
        // TODO: print_timestamp... where to put it and how to format it? HH:MM:SS?
        // default formatting: {PREFIX}{[SEVERITY]}{TAG}:
#if OS_CAPS(CORE_TIME)
        if (config->print_timestamp) {
            // TODO: format timestamp
            // char time_str[32];
            // stopwatch_time_str(config->clock, time_str, sizeof(time_str));
            // stream_write_str(stream, time_str, false);
            // stream_write_str(stream, " ", false);
        }
#endif
#if OS_CAPS(CORE_ANSI)
        if (config->prefix != NULL) {
            ansi_log_style_print(ansi, config->prefix, LOG_PREFIX_ANSI_STYLE, LOG_PREFIX_ANSI_FG, LOG_PREFIX_ANSI_BG);
            // stream_write_char(stream, '(');
            // stream_write_str(stream, config->prefix, false);
            // stream_write_char(stream, ')');
        }
#endif
        if (config->print_severity) {
            if (config->prefix != NULL) {
                stream_write_char(stream, ' ');
            }
            stream_write_str(stream, log_get_severity_tag(severity), false);
        }
        if (config->print_tag && config->tag != NULL) {
            if (config->print_severity) {
                stream_write_char(stream, ' ');
            }
#if OS_CAPS(CORE_ANSI)
            ansi_log_style_print(ansi, config->tag, LOG_TAG_ANSI_STYLE, LOG_TAG_ANSI_FG, LOG_TAG_ANSI_BG);
#else
            stream_write_str(stream, config->tag, false);
#endif
        }
        if (config->prefix != NULL || config->print_severity || (config->print_tag && config->tag != NULL)) {
            stream_write_str(stream, ": ", false);
        }
    }
#if OS_CAPS(CORE_ANSI)
    return style;
#endif
}

static code_t __log_stream_write_end(ilog_writer_t *log, log_config_t *config, stream_t *stream, 
#if OS_CAPS(CORE_ANSI)
    ansi_style_t *style, 
#endif
    log_severity_t severity, code_t code, char *format, va_list valist) {
#if OS_CAPS(CORE_ANSI)
    ansi_log_t *ansi = log->type == LOG_WRITER_TYPE_CLI ? &((icli_log_writer_t*)log)->cli->ansi : &__def_log.base.cli->ansi;
    int remaining = stream_remaining(stream, STREAM_CHANNEL_WRITE);
    // TODO: if stream runs out of length, style may not be properly reverted
    // and bleed into the next log line. need to either chunk the message or
    // ensure that the style is properly reverted at the end of the message
    ansi_log_style_end(ansi);
#endif

#if !CFG_PORT_LOG_ADD_NEWLINE
#if OS_CAPS(CORE_CLI)
        cli_newline(((icli_log_writer_t*)log)->cli, true);
#else
        if (stream == NULL) {
            return CODE_NULL_REF;
        }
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
#endif
#endif

    log->status = LOG_WRITER_STATUS_FLUSHING;

    if (log->flush == NULL || log->flush(log) < CODE_SUCCESS) {
#if CAPS(CORE, ATOMIC)
        atomic_op_t *op = NULL;
        // TODO: other mutex types? persistent/global?
        if (config->mutex_type == LOG_MUTEX_TRANSIENT) {
            op = atomic_transient_begin();
        }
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
            if (config->mutex_type == LOG_MUTEX_TRANSIENT) {
                atomic_transient_end(op);
            }
        }
#endif
    }

#if OS_CAPS(CORE_ANSI)
    ansi_style_dispose(style);
#endif

    log->status = LOG_WRITER_STATUS_IDLE;
    return CODE_SUCCESS;
}
#endif

// #pragma GCC push_options
// #pragma GCC optimize ("O0")
volatile static bool __log_should_write(ilog_writer_t **log, log_config_t **config, log_severity_t severity) {
    if (!__logging_initialized) {
        return false;
    }

    if (*log == NULL) {
        *log = def_log();
    }

    if (*config == NULL) {
        *config = &(*log)->config;
        if (*config == NULL) {
            // *config = &__def_log.base.base.base.config;
            *config = &LOG_CONFIG();
        }
    }

    if ((*log)->should_write != NULL) {   
        return (*log)->should_write(*log, *config, severity);
    } else if ((*config)->threshold == LOG_NONE || severity < (*config)->threshold) {
        return false;
    }

    return true;
}

void log_write(ilog_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(log, config, severity, code, msg, valist);
    va_end(valist);
}

void log_writev(ilog_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    if (config != NULL && config->log_writer != NULL && log != config->log_writer) {
        log = config->log_writer;
    }

    if (!__log_should_write(&log, &config, severity)) {
        vprintf(msg, valist);
        log->result = CODE_UNHANDLED;
        return;
    }

    if (log->status == LOG_WRITER_STATUS_ERROR) {
#if DEBUG
        if (log->result == CODE_SUCCESS) {
            log->result = CODE_INVALID_STATE;
        }
        hal_sys_panic(log->result, "log_write: log writer is already in an error state");
#endif
        return;
    } else if (log->status != LOG_WRITER_STATUS_IDLE) {
        // TODO: queue log entries if already writing... this is too treacherous, needs to be rethought
        // and completely bulletproof so we don't have concurrency issues, deadlocks, stack overflows, etc.
        // log_entry_t *entry = pool_take(&__log_entry_pool);
        // entry->severity = severity;
        // entry->code = code;
        // entry->msg = msg;
        // // TODO: can we actually copy the valist? or do we need to pass it as a pointer?
        // // or do something much more complicated...
        // // this is likely to fail if ever reached
        // // since whatever valist points to on the stack will be gone by the time it's used
        // va_copy(entry->valist, valist);
        // queue_enqueue(&log->state->queue, entry);
        log->result = CODE_RESOURCE_UNAVAILABLE;
        return;
    } else {
        log->status = LOG_WRITER_STATUS_WRITING;
    }

    // TODO: should we always check for log->writev implementation first?
    // or handle known types first and then fall back to writev?
    if (log->writev != NULL && log->writev != log_writev) {
        // TODO: should we try calling log->writev here even if not set to LOG_WRITER_TYPE_CUSTOM? 
        // better than falling back to the default log writer?
        log->writev(log, config, severity, code, msg, valist);
        if (log->flush != NULL) {
            log->status = LOG_WRITER_STATUS_FLUSHING;
            log->flush(log);
        }
    } else {
#if OS_CAPS_OR(CORE_CLI, CORE_STREAM)
        stream_t *stream = def_log_stream();

        // stream_t *stream = log->cli != NULL ? log->cli->stream : (log->stream != NULL ? log->stream : NULL);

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

            // TODO: need to decouple logging and ansi so it can work with cli/ansi disabled
#if OS_CAPS(CORE_ANSI)
            ansi_style_t *style = __log_stream_write_begin(log, config, stream, severity, code);

            if (style == NULL) {
                // TODO: need to track errors outside of just logging, especially when we can't log them
                log->status = LOG_WRITER_STATUS_IDLE;
                return;
            }
#else
            __log_stream_write_begin(log, config, stream, severity, code);
#endif

            stream_write_str(stream, msg, false);

            log->result = __log_stream_write_end(log, config, stream, 
#if OS_CAPS(CORE_ANSI)
                style, 
#endif
                severity, code, msg, valist);
            
            if (log->result != CODE_SUCCESS) {
                // TODO: handle error
                log->status = LOG_WRITER_STATUS_ERROR;
            } else {
                log->status = LOG_WRITER_STATUS_FLUSHING;
            }
        }
#endif

        if (log->status == LOG_WRITER_STATUS_WRITING) {
            if (log->type == LOG_WRITER_TYPE_BUF) {
                ibuf_log_writer_t *buf_log = (ibuf_log_writer_t*)log;
                void *buf = buf_log->buf->buf;
                // fallback to a static default buffer if no cli or stream is available on the log_writer
#if OS_CAPS(CORE_ANSI)
                ansi_style_t *style = log_get_severity_ansi_style(severity);
                char *p = mem->ccpy(buf, style->buf, 0, buf_log->buf->size - 1);
#else
                char *p = buf;
#endif
                char *end = buf + sizeof(__def_log_buffer);
                if (config->prefix != NULL) {
                    p = mem->ccpy(p, config->prefix, 0, end - p) - 1;
                }
                if (config->print_severity) {
                    p = mem->ccpy(p, log_get_severity_tag(severity), 0, end - p) - 1;
                }
                if (config->print_tag && config->tag != NULL) {
#if OS_CAPS(CORE_ANSI)
                    ansi_style_t *tag_style = ansi_style_take();
                    ansi_style_set(tag_style, LOG_TAG_ANSI_STYLE, LOG_TAG_ANSI_FG, LOG_TAG_ANSI_BG);
                    p = mem->ccpy(p - 1, style->buf, 0, buf_log->buf->size - 1);
#endif
                    p = mem->ccpy(p - 1, config->tag, 0, end - p);
#if OS_CAPS(CORE_ANSI)
                    ansi_style_revert(tag_style, style);
                    p = mem->ccpy(p - 1, tag_style, 0, buf_log->buf->size - 1);
                    ansi_style_dispose(tag_style);
#endif
                }
                p = mem->ccpy(p - 1, ": ", 0, end - p);
                p = mem->ccpy(p - 1, msg, 0, end - p);
#if OS_CAPS(CORE_ANSI)
                p = mem->ccpy(p - 1, ANSI_ESCAPE ANSI_CSI ANSI_RESET ANSI_GRAPHICS_END, 0, end - p);
#endif

#if !CFG_PORT_LOG_ADD_NEWLINE
                p = mem->ccpy(p - 1, "\n", 0, end - p);
#endif

                // TODO: should atomic ops be used here? or leave that to the hal layer?
#if CAPS(CORE, ATOMIC)
                // TODO: implement other LOG_MUTEX options?
                atomic_op_t *op = NULL;
                if (config->mutex_type == LOG_MUTEX_TRANSIENT) {
                    op = atomic_transient_begin();
                } else if (config->mutex_type == LOG_MUTEX_GLOBAL) {
                    if (unlikely(__global_log_mutex == NULL)) {
                        __global_log_mutex = atomic_op_create();
                    }
                    op = __global_log_mutex;
                }
#endif
                hal_log_write(log, config, severity, code, buf, valist);
#if CAPS(CORE, ATOMIC)
                if (op != NULL) {
                    if (config->mutex_type == LOG_MUTEX_TRANSIENT) {
                        atomic_transient_end(op);
                    } else {
                        atomic_op_end(op);
                    }
                }
#endif

#if OS_CAPS(CORE_ANSI)
                ansi_style_dispose(style);
#endif

                if (log->flush != NULL) {
                    log->status = LOG_WRITER_STATUS_FLUSHING;
                    log->flush(log);
                }
            } else if (log->type == LOG_WRITER_TYPE_CUSTOM || 
                (log->writev != NULL && log->writev != log_writev)) {
                // TODO: should we try calling log->writev here even if not set to LOG_WRITER_TYPE_CUSTOM? 
                // better than falling back to the default log writer?
                log->writev(log, config, severity, code, msg, valist);
                if (log->flush != NULL) {
                    log->status = LOG_WRITER_STATUS_FLUSHING;
                    log->flush(log);
                }
            } else {
                // don't know how to write to this log writer type, just use the default log writer
                error(CODE_INVALID_PARAM, "log_write: log writer type %d is unknown or unimplemented", log->type);
                log_write(def_log(), &def_log_config, severity, code, msg, valist);
                return;
            }
        }
    }

    if (log->status != LOG_WRITER_STATUS_ERROR) {
        log->result = CODE_SUCCESS;
        log->status = LOG_WRITER_STATUS_IDLE;
    }

#if CFG_LOG_QUEUE_ENABLED
    if (log->state->queue.count > 0) {
        log_entry_t *entry = queue_dequeue(&log->state->queue);
        if (entry != NULL) {
            log_write(log, config, entry->severity, entry->code, entry->msg, entry->valist);
            pool_return(&__log_entry_pool, entry);
        } else {
            error(CODE_COLLECTION_EMPTY, "log_write: failed to dequeue log entry, count > 0 but entry is NULL");
        }
    }
#endif
}
// #pragma GCC pop_options

#if OS_CAPS(CORE_MARKDOWN)
void markdown(log_config_t *config, log_severity_t severity, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_markdownv(&__def_log.base, config, severity, code, msg, valist);
    va_end(valist);
}

void log_markdown(icli_log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_markdownv(log, config, severity, code, msg, valist);
    va_end(valist);
}

void log_markdownv(icli_log_writer_t *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    ilog_writer_t *p = (ilog_writer_t*)&log->base.base;
    if (!__log_should_write(&p, &config, severity)) {
        return;
    }

    if (log->cli->stream != NULL) {
        ansi_style_t *style = __log_stream_write_begin(&log->base.base, config, log->cli->stream, severity, code);
        md_writev(&log->cli->md, msg, valist);
        __log_stream_write_end(&log->base.base, config, log->cli->stream, style, severity, code, msg, valist);
    } else {
        error(CODE_NULL_REF, "log_markdown: stream is NULL");
    }
}
#endif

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

#if OS_CAPS(CORE_CLI)
void log_heading(log_config_t *config, cli_heading_t *heading, char *format, va_list valist) {
    // TODO: styling and/or severity options?
    cli_writer_t *cli = __def_log.base.cli;

    if (config != NULL && config->log_writer != NULL) {
        if (config->log_writer->type == LOG_WRITER_TYPE_CLI) {
            icli_log_writer_t *cli_log = (icli_log_writer_t*)config->log_writer;
            cli = cli_log->cli;
        } else {
            // TODO: warn that the provided log writer is not a CLI writer?
            log_warn(config, "cli_heading: config->log_writer is not a CLI writer and will be ignored");
        }
    }
    
    cli_heading(cli, heading, true, format, valist);

    __def_log.base.cli->stream->flush(__def_log.base.cli->stream);
}

void log_heading1(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(config, &cli_heading1, msg, valist);
    va_end(valist);
}

void heading1(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(&def_log_config, &cli_heading1, msg, valist);
    va_end(valist);
}

void log_heading2(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(config, &cli_heading2, msg, valist);
    va_end(valist);
}

void heading2(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(&def_log_config, &cli_heading2, msg, valist);
    va_end(valist);
}

void log_heading3(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(config, &cli_heading3, msg, valist);
    va_end(valist);
}

void heading3(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(&def_log_config, &cli_heading3, msg, valist);
    va_end(valist);
}
#else
static const char __heading_exclam[] = "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!";
static const char __heading_up[] = "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^";
static const char __heading_eq[] = "=========================================================";
static const char __heading_dash[] = "---------------------------------------------------------";

void log_heading(log_config_t *config, const char *heading, char *format, va_list valist) {
    // TODO: styling and/or severity options?
    log_write(NULL, config, LOG_NONE, CODE_NONE, (char *)heading);
    log_writev(NULL, config, LOG_NONE, CODE_NONE, format, valist);
    log_write(NULL, config, LOG_NONE, CODE_NONE, (char *)heading);
}

void log_heading1(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(config, __heading_exclam, msg, valist);
    va_end(valist);
}

void heading1(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(&def_log_config, __heading_exclam, msg, valist);
    va_end(valist);
}

void log_heading2(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(config, __heading_eq, msg, valist);
    va_end(valist);
}

void heading2(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(&def_log_config, __heading_eq, msg, valist);
    va_end(valist);
}

void log_heading3(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(config, __heading_dash, msg, valist);
    va_end(valist);
}

void heading3(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_heading(&def_log_config, __heading_dash, msg, valist);
    va_end(valist);
}
#endif

void log_debug(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(config ? config->log_writer : NULL, config, LOG_DEBUG, 0, msg, valist);
    va_end(valist);
}

void debug(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(NULL, NULL, LOG_DEBUG, 0, msg, valist);
    va_end(valist);
}

void log_verbose(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(config ? config->log_writer : NULL, config, LOG_VERBOSE, 0, msg, valist);
    va_end(valist);
}

void verbose(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(NULL, NULL, LOG_VERBOSE, 0, msg, valist);
    va_end(valist);
}

void log_info(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(config ? config->log_writer : NULL, config, LOG_INFO, 0, msg, valist);
    va_end(valist);
}

void info(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(NULL, NULL, LOG_INFO, 0, msg, valist);
    va_end(valist);
}

void log_warn(log_config_t *config, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(config ? config->log_writer : NULL, config, LOG_WARN, 0, msg, valist);
    va_end(valist);
}

void warn(char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(NULL, NULL, LOG_WARN, 0, msg, valist);
    va_end(valist);
}

code_t log_error(log_config_t *config, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(config ? config->log_writer : NULL, config, LOG_ERROR, code, msg, valist);
    va_end(valist);
    return code;
}

code_t error(code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(NULL, NULL, LOG_ERROR, code, msg, valist);
    va_end(valist);
    return code;
}

code_t log_fatal(log_config_t *config, code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    log_writev(config ? config->log_writer : NULL, config, LOG_FATAL, code, msg, valist);
    va_end(valist);
    return code;
}

code_t fatal(code_t code, char *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    hal_sys_panicv(code, msg, valist);
    va_end(valist);
    
    return code;
}





/********* BIN PRINTING *********/
static char bin_buf[LOG_DEF_BUFFER_SIZE];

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