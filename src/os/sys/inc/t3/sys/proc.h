#pragma once


#include "t3/sys/core.h"
#include "t3/io/cpu.h"
#include "t3/nullable.h"


#if OS_CAPS(SYS_PROC)


#define CFG_SYS_PROC_VERIFY_MULTICORE_LAUNCH 0

#define PROC_CURRENT (CPU_CORE_CURRENT->active_proc)

typedef struct {
    char *name;
    nullable_uint32_t proc_id;
    cpu_core_t *target_cpu_core;
    nullable_uint8_t target_cpu_id;
    nullable_uint8_t target_cpu_core_num;
    priority_t priority;
    proc_handler_t init;
    proc_handler_t start;
    proc_handler_t update;
    // called once when the proc is asked to end, before it exits
    proc_handler_t stop;
    proc_handler_t dispose;
    // called when update fails. returning CODE_SUCCESS keeps the proc running, anything
    // else is the code it exits with. without a handler a failed update ends the proc.
    proc_error_handler_t error_handler;
    proc_run_mode_t run_mode;
    // standard streams. NULL: the one of the proc that calls proc_init, if there is one.
    struct __stream *in;
    struct __stream *out;
    struct __stream *err;
    void *state;
    impl_t impl;
} proc_config_t;

#define PROC_CONFIG_DEFAULTS \
    .name = NULL, \
    .proc_id = NULLABLE_EMPTY(uint32), \
    .target_cpu_core = NULL, \
    .target_cpu_id = NULLABLE_EMPTY(uint8), \
    .target_cpu_core_num = NULLABLE_EMPTY(uint8), \
    .priority = PRIORITY_DEFAULT, \
    .init = NULL, \
    .start = NULL, \
    .update = NULL, \
    .stop = NULL, \
    .dispose = NULL, \
    .error_handler = NULL, \
    .run_mode = PROC_RUN_MODE_ASYNCHRONOUS, \
    .in = NULL, \
    .out = NULL, \
    .err = NULL, \
    .state = NULL, \
    .impl = NULL
#define PROC_CONFIG(...) CONFIG(proc_config_t, PROC_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))


int proc_priority_compare(datatype_comparison_t *comparison);

code_t proc_init(proc_t *self, proc_config_t *config);
// code_t proc_init(proc_t *self, proc_id_t id, cpu_id_t cpu, inst_num_t target_cpu_core, priority_t priority, proc_handler_t init, 
//     proc_handler_t update, proc_handler_t dispose, proc_error_handler_t error_handler, void *state);
// TODO: rename to proc_launch?
code_t proc_run_async(proc_t *self);
code_t proc_start(proc_t *self);
code_t proc_update(proc_t *self);
code_t proc_stop(proc_t *self);
/**
 * Ask a proc to end with an exit code. Safe to call from the proc's own update and from
 * outside. The proc does not end inside this call: the scheduler of its core runs its
 * stop handler and exits it on the next pass. Then `on_exit` is emitted and `retval` is
 * the code. A proc that is done with its work calls this on itself.
 */
code_t proc_request_exit(proc_t *self, code_t exit_code);
// requests the process to stop gracefully, and after waiting for the specified timeout, it will return an error code if the process hasn't stopped
code_t proc_stop_wait(proc_t *self, ticks_t timeout);
// requests the process to stop gracefully, and after waiting for the specified timeout, it will forcefully terminate the process if it hasn't stopped
code_t proc_stop_exit(proc_t *self, ticks_t timeout, code_t exit_code);
code_t proc_exit(proc_t *self, code_t exit_code);
bool proc_is_running(proc_t *self);
// continually updates the proc in a synchronous loop until it is stopped or disposed
void proc_monitor(proc_t *self);
// updates the proc by one frame depending on the proc's status
code_t proc_monitor_async(proc_t *self);
void proc_sleep(proc_t *self, ticks_t ticks);
bool proc_is_active(proc_t *self);
/*
 * Memory of a proc. See "Memory" in docs/runtime-modules.md. Needs TRACK_ALLOCS, without
 * it proc_alloc is a plain allocation and nothing is freed or counted on exit.
 */
/**
 * Allocate zeroed memory that belongs to the proc. It is freed when the proc ends, so a
 * proc that only uses this can't leak. Free it earlier with proc_free.
 */
void *proc_alloc(proc_t *self, size_t size);
void proc_free(proc_t *self, void *ptr);
/**
 * What is allocated right now that was allocated while this proc was running: its own
 * memory, and what the framework allocated in calls the proc made.
 */
void proc_mem_stats(proc_t *self, mem_owner_stats_t *out_stats);
// called once by the scheduler: from then on allocations record the running proc
void proc_install_mem_owner();

/**
 * Give a proc its arguments. They are copied. Call it before the proc starts.
 */
code_t proc_set_args(proc_t *self, int argc, char **argv);
/**
 * Argument @index of a proc, or @def if it has fewer. Index 0 is its name.
 */
const char *proc_arg(proc_t *self, int index, const char *def);

/*
 * Output of a proc for whoever uses it, as opposed to the log. Written to its `out` (or
 * `err`) stream. Without a stream nothing is written and CODE_UNHANDLED is returned,
 * which is not a failure: a proc started at boot has no terminal.
 */
code_t proc_print(proc_t *self, const char *format, ...);
code_t proc_println(proc_t *self, const char *format, ...);
code_t proc_eprintln(proc_t *self, const char *format, ...);
/**
 * Read what is waiting on the `in` stream of a proc, without waiting for more.
 * @return bytes read, 0 if there is nothing right now or no `in` stream. Use
 *         proc_in_ended to tell "nothing yet" from "the input is over".
 */
vlen_t proc_read(proc_t *self, void *buf, len_t size);
bool proc_in_ended(proc_t *self);
code_t proc_yield();
code_t proc_resume();

#endif
