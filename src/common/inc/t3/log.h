#pragma once

#include "t3_common.h"
#include "t3/atomic.h"
#include <stdarg.h>



// TODO: need to unfuck this dependency mess between logging and components...
// logging shouldn't depend on components or much else, but still needs to
// be able to reference things like stream which then can't directly reference logging
// so there needs to be a way to break this circular dependency
// for example, log_config lives in components, but log_writer lives in logging
// and log_config can't know anything about log_writer which can be problematic

#if OS_CAPS(CORE_LOG)


#define CFG_CORE_LOG_MAX_MSG_LEN 512


typedef struct __log_writer_state log_writer_state_t;
typedef struct __ilog_writer ilog_writer_t;
typedef struct __log_config log_config_t;

typedef str_t(*log_entry_formatter)(log_config_t *config, log_severity_t severity, code_t code);
typedef char *(*log_tagger_t)(void *source);

// moved to atomic.h as a generic mutex type enum
// #if OS_CAPS(CORE_ATOMIC)
// typedef enum {
//     // no mutex/locking when logging
//     LOCK_SCOPE_NONE,
//     // use a singleton mutex that is shared by other components
//     LOCK_SCOPE_GLOBAL,
//     // create and retain a persistent mutex that is used every time
//     LOCK_SCOPE_LOCAL,
//     // try to use a transient atomic op each time if any are available
//     LOCK_SCOPE_TRANSIENT,
//     // use custom locking logic that is provided by the caller
//     LOCK_SCOPE_CUSTOM,
// } log_lock_scope_t;
// #endif

typedef struct __log_config {
    log_severity_t threshold;
    bool print_severity;
    bool print_tag;
    bool panic_on_fatal;
    char *tag;
    len_t max_msg_len;
    // TODO: this is awkward because it's really expecting the source of a component_log,
    // but it's not clear how to make that work from here without a circular dependency
    // since this will end up being called by the log_writer, not the component_log
    // and the log_writer doesn't know anything about the component_log
    log_tagger_t get_tag; 
    char *prefix;
    short indent;
    unsigned int log_counter;
    log_entry_formatter format_entry_prefix;
    ilog_writer_t *log_writer;
#if HAL_CAPS(TIME)
    bool print_timestamp;
    // stopwatch_t *clock;
#endif
#if OS_CAPS(CORE_ATOMIC)
    lock_scope_t mutex_type;
#endif
// #if OS_CAPS(CORE_EVENTS)
//     event_t on_before_write;
//     event_t on_after_write;
// #endif
} log_config_t;


#if OS_CAPS(CORE_TIME) 
#define __LOG_CONFIG_TIME_ARGS() , NULL, false 
#else
#define __LOG_CONFIG_TIME_ARGS()
#endif
#if OS_CAPS(CORE_ATOMIC)
#define __LOG_CONFIG_ATOMIC_ARGS() , LOCK_SCOPE_NONE
#else
#define __LOG_CONFIG_ATOMIC_ARGS()
#endif

#define __LOG_CONFIG_OPT_ARGS() __LOG_CONFIG_TIME_ARGS() __LOG_CONFIG_ATOMIC_ARGS()

#define LOG_CONFIG_DEFAULT \
    .threshold=LOG_VERBOSE, \
    .max_msg_len=CFG_CORE_LOG_MAX_MSG_LEN, \
    .print_severity=true, \
    .print_tag=true, \
    .panic_on_fatal=true, \
    .tag=NULL, \
    .get_tag=NULL, \
    .prefix=NULL, \
    .indent=0, \
    .log_counter=0, \
    .format_entry_prefix=NULL, \
    .log_writer=NULL
#define LOG_CONFIG(...) CONFIG(log_config_t, LOG_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef enum {
    LOG_WRITER_STATUS_IDLE,
    LOG_WRITER_STATUS_WRITING,
    LOG_WRITER_STATUS_FLUSHING,
    LOG_WRITER_STATUS_ERROR
} log_writer_status_t;

typedef enum {
    LOG_WRITER_TYPE_UNKNOWN,
    LOG_WRITER_TYPE_BUF,
    LOG_WRITER_TYPE_STREAM,
    LOG_WRITER_TYPE_CLI,
    LOG_WRITER_TYPE_CUSTOM,
} log_writer_type_t;

typedef struct __ilog_writer {
    log_config_t config;
    log_writer_type_t type;
    impl_t impl;
    log_writer_status_t status;
    code_t result;
    void *state;
    bool (*should_write)(struct __ilog_writer *self, log_config_t *config, log_severity_t severity);
    void (*write)(struct __ilog_writer *self, log_config_t *config, log_severity_t severity, code_t code, char *msg, ...);
    void (*writev)(struct __ilog_writer *self, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist);
    code_t (*flush)(struct __ilog_writer *self);
} ilog_writer_t;


// TODO: different types of log_writer's? (e.g. cli, file, stream, etc.)

#endif


