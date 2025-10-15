#pragma once


#include "t3/sys/core.h"


#if OS_CAPS(SYS_TASK)


typedef struct __task_manager task_manager_t;


typedef enum {
    TASK_AWAIT_FLAG_NONE = 0x00,
    TASK_AWAIT_FLAG_ASYNC = 0x01,
} task_await_flag_t;

typedef struct __task task_t;

typedef struct __task {
    priority_t priority;
    id32_t id;
    code_t result;
    // user state associated with the task, if any
    void *state;
    // used internally to store context for resuming synchronous tasks
    void *context;
    // flags used internally to track task state and options
    task_await_flag_t flags;
    void (*resume)(task_t *task);
    void (*dispose)(task_t *task);
    bool is_completed;
} task_t;


typedef struct __task_manager {
    code_t (*add_task)(task_manager_t *self, task_t *task, ticks_t timeout);
    code_t (*complete_task)(task_manager_t *self, task_t *task);
    impl_t impl;
} task_manager_t;


// create a new task (or take one from the pool if configured), initializing it with the given resume and dispose functions, and state.
task_t *task_create(priority_t priority, void (*resume)(task_t *task), void (*dispose)(task_t *task), void *state);
// initialize a task with the given resume and dispose functions, and state.
code_t task_init(task_t *task, priority_t priority, void (*resume)(task_t *task), void (*dispose)(task_t *task), void *state);
// asynchronously wait for the task to complete, which requires the task to have a resume function
// set on it. immediately calls the resume function if the task is completed.
code_t task_await_async(task_t *task);
// asynchronously wait for the task to complete, which requires the task to have a resume function
// set on it. immediately calls the resume function if the task is completed.
// timeout is in ticks, 0 means wait indefinitely.
// if timeout is >0 and the task does not complete within the timeout, the resume function
// is called with CODE_TIMEOUT set as it's result.
code_t task_await_for_async(task_t *task, ticks_t timeout);
// synchronously wait for the task to complete, which does not require the task to have a resume function
// set on it, but will call resume if it is set. immediately returns if the task is completed.
// this will yield the current context until the task is completed, at which point the task's result
// will be set and control returned to the caller.
code_t task_await(task_t *task);
// synchronously wait for the task to complete, which does not require the task to have a resume function
// set on it, but will call resume if it is set. immediately returns if the task is completed.
// this will yield the current context until the task is completed, at which point the task's result
// will be set and control returned to the caller.
// timeout is in ticks, 0 means wait indefinitely.
// if timeout is >0 and the task does not complete within the timeout, returns CODE_TIMEOUT
// but does not call the task's resume function.
code_t task_await_for(task_t *task, ticks_t timeout);
// mark the task as completed successfully, setting its result to CODE_SUCCESS and triggering it's resume function if set.
code_t task_complete(task_t *task);
// mark the task as completed with the given result code, triggering it's resume function if set.
code_t task_complete_result(task_t *task, code_t result);
// check if the task is valid and completed
bool task_is_completed(task_t *task);
// dispose of the task, calling its dispose function if set, and returning it to the internal pool.
void task_dispose(task_t *task);

datatype_compare_t task_compare_default();


code_t task_manager_init(task_manager_t *self, impl_t impl,
    code_t (*add_task)(task_manager_t *self, task_t *task, ticks_t timeout), 
    code_t (*complete_task)(task_manager_t *self, task_t *task));


#endif
