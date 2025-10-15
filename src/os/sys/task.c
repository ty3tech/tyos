#include "t3/sys/task.h"
#include "t3/sys/context.h"
#include "t3/core/log.h"
#include "t3/containers/pool.h"


#if OS_CAPS(SYS_TASK)


static pool_t __task_pool;
static idgen_t __task_idgen = IDGEN_INIT;

static void __task_reset(task_t *task) {
    if (task == NULL) {
        return;
    }
    task->state = NULL;
    task->resume = NULL;
    task->dispose = NULL;
    task->is_completed = false;
}

task_t *task_create(priority_t priority, void (*resume)(task_t *task), void (*dispose)(task_t *task), void *state) {
    task_t *task = pool_take(&__task_pool);
    if (task == NULL) {
        fatal(_os_code, "Failed to allocate task from pool");
        return NULL;
    }
    if_not_try(task_init(task, priority, resume, dispose, state)) {
        fatal(_os_code, "Failed to initialize task");
        pool_return(&__task_pool, task);
        return NULL;
    }
    return task;
}

code_t task_init(task_t *self, priority_t priority, void (*resume)(task_t *task), void (*dispose)(task_t *task), void *state) {
    validatecs(self != NULL, CODE_NULL_REF, "task is null");
    validatecs(resume != NULL, CODE_NULL_REF, "task resume is null");

    self->id = idgen_next(&__task_idgen);
    self->priority = priority;
    self->state = state;
    self->resume = resume;
    self->dispose = dispose;
    self->is_completed = false;
    self->flags = TASK_AWAIT_FLAG_NONE;
    self->result = CODE_UNHANDLED;
    self->context = NULL;

    return CODE_SUCCESS;
}

code_t task_await_async(task_t *task) {
    return task_await_for_async(task, 0);
}

code_t task_await_for_async(task_t *task, ticks_t timeout) {
    validatecs(task != NULL, CODE_NULL_REF, "task_await: task is null");

    set_flags(task->flags, TASK_AWAIT_FLAG_ASYNC, true);

}

code_t task_await(task_t *task) {
    return task_await_for(task, 0);
}

code_t task_await_for(task_t *task, ticks_t timeout) {
    validatecs(task != NULL, CODE_NULL_REF, "task_await: task is null");
    if (task->is_completed) {
        return CODE_SUCCESS;
    }
    if (task->resume == NULL) {
        error(CODE_INVALID_STATE, "task_await: task resume function is null");
        return CODE_INVALID_STATE;
    }

    set_flags(task->flags, TASK_AWAIT_FLAG_ASYNC, false);


}

code_t task_complete(task_t *task) {
    return task_complete_result(task, CODE_SUCCESS);
}

code_t task_complete_result(task_t *task, code_t result) {
    validatecs(task != NULL, CODE_NULL_REF, "task_complete_result: task is null");
    if (task->is_completed) {
        // warn("task_complete_result: task is already completed");
        task_dispose(task);
        return error(CODE_INVALID_STATE, "task_complete_result: task is already completed");
    }
    task->result = result;
    task->is_completed = true;
    if (task->resume != NULL) {
        task->resume(task);
    }
    if (has_flags(task->flags, TASK_AWAIT_FLAG_ASYNC)) {
        // async await, do not dispose the task here, it is the responsibility of the awaiter to dispose the task
        if (task->resume != NULL) {
            task->resume(task);
        } else {
            error(CODE_INVALID_STATE, "task_complete_result: task resume function is null but task is marked as async");
        }
        task_dispose(task);
    } else {
        // sync await, need to resume the caller context
        if (task->resume != NULL) {
            task->resume(task);
        }
        
    }
    return CODE_SUCCESS;
}

bool task_is_completed(task_t *task) {
    if (task == NULL) {
        error(CODE_NULL_REF, "task_is_completed: task is null");
        return false;
    }
    return task->is_completed;
}

void task_dispose(task_t *task) {
    if (task == NULL) {
        error(CODE_NULL_REF, "task_dispose: task is null");
        return;
    }
    if (task->dispose != NULL) {
        task->dispose(task);
    }
    __task_reset(task);
    if (!pool_return(&__task_pool, task)) {
        error(CODE_FREE_FAIL, "Failed to return task to pool");
    }
}

static bool __is_initialized = false;
static void __initialize_tasks(void *args) {
    if (__is_initialized) {
        return;
    }
    __is_initialized = true;

    pool_config_t config = POOL_CONFIG(
        .auto_expand = true,
        .item_init.prealloc = true,
        .item_type.datatype = DATATYPE_OBJECT,
        .item_type.size_hint = sizeof(task_t),
        .init_capacity = 8,
        .max_capacity = 0,
        .preserve_returned_values = true
    );
    if_not_try(pool_init(&__task_pool, &config)) {
        fatal(_os_code, "Failed to initialize task pool");
    }
}

static int __task_compare(datatype_comparison_t *comparison) {
    task_t *taska = (task_t *)comparison->a;
    task_t *taskb = (task_t *)comparison->b;

    if (taska->is_completed && !taskb->is_completed) {
        return 1; // completed tasks are "greater" than incomplete tasks
    } else if (!taska->is_completed && taskb->is_completed) {
        return -1; // incomplete tasks are "less" than completed tasks
    } else {
        // both are either completed or not completed, compare by priority
        return taska->priority - taskb->priority;
    }
}


datatype_compare_t task_compare_default() {
    return __task_compare;
}




/******** TASK_MANAGER *********/

code_t task_manager_init(task_manager_t *self, impl_t impl,
    code_t (*add_task)(task_manager_t *self, task_t *task, ticks_t timeout), 
    code_t (*complete_task)(task_manager_t *self, task_t *task)) {
    validatecs(self != NULL, CODE_NULL_REF, "task_manager_init: self is null");
    validatecs(add_task != NULL, CODE_NULL_REF, "task_manager_init: add_task is null");
    validatecs(complete_task != NULL, CODE_NULL_REF, "task_manager_init: complete_task is null");
    self->add_task = add_task;
    self->complete_task = complete_task;
    self->impl = impl;
    return CODE_SUCCESS;
}






STARTUP_TASK(__initialize_tasks, PRIORITY_DEFAULT, NULL);

#endif