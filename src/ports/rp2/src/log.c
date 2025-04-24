#include "t3/rp2/core.h"
#include "t3/hal/log.h"
#include "pico/async_context_threadsafe_background.h"
#include <string.h>


#if OS_CAPS(CORE_LOG)

typedef struct {
    ilog_writer_t *log;
    char *msg;
} log_write_worker_data_t;


static async_context_threadsafe_background_t log_async_context_threadsafe_background;
static async_context_t *log_async_context;

async_when_pending_worker_t *log_write_worker = NULL;


static void __dispose_worker_data(async_when_pending_worker_t *worker) {
    if (worker->user_data != NULL) {
        log_write_worker_data_t *worker_data = worker->user_data;
        mem->free(worker_data->msg);
        mem->free(worker_data);
        worker->user_data = NULL;
    }
    worker->work_pending = false;
}

static void log_do_write(async_context_t *context, async_when_pending_worker_t *worker) {
    log_write_worker_data_t *worker_data = worker->user_data;

    // event_emit(&worker_data->log->on_before_write, worker_data->log, worker_data->msg);
    
    printf("%s\r\n", worker_data->msg);
        
    // event_emit(&worker_data->log->on_write, worker_data->log, worker_data->msg);

    // worker_data->log->log_counter++;

    __dispose_worker_data(worker);
}

static async_when_pending_worker_t *__create_async_worker() {
    async_when_pending_worker_t *worker = mem->alloc(sizeof(async_when_pending_worker_t));
    worker->work_pending = false;
    worker->user_data = NULL;
    worker->next = NULL;
    worker->do_work = log_do_write;

    if (!async_context_add_when_pending_worker(log_async_context, worker)) {
        panic("async_context_add_when_pending_worker failed");
    }

    return worker;
}

__initializer__(hal_logging,
    // stdio_init_all();
)

void hal_log_init(ilog_writer_t *log) {
    __initialize__(hal_logging);
    
    // async_context_threadsafe_background_config_t config = async_context_threadsafe_background_default_config();
    // config.low_priority_irq_handler_priority = PICO_LOWEST_IRQ_PRIORITY;
    // if (async_context_threadsafe_background_init(&log_async_context_threadsafe_background, &config)) {
    //     log_async_context = &log_async_context_threadsafe_background.core;
    // } else {
    //     panic("Failed to initialize log async context");
    // }
}

// TODO: this was a previous attempt at safe async logging, but not sure if it ever worked or is needed anymore
// code_t __hal_log_write(ilog_writer_t *log, char *msg, log_severity_t sev) {
//     if (log_async_context == NULL) {
// #if DEBUG
//         panic("log_async_context is NULL, must call hal_log_init first");
// #else
//         hal_log_init(log);
// #endif
//     }

//     // async_context_acquire_lock_blocking(log_async_context);

//     async_when_pending_worker_t *worker = log_write_worker;

//     while (worker == NULL || worker->work_pending) {
//         if (worker == NULL) {
//             worker = __create_async_worker();
//         } else if (worker->next == NULL) {
//             // create new worker at the end of the list
//             worker->next = __create_async_worker();           
//             worker = worker->next;
//         } else {
//             // keep searching for an available worker
//             worker = worker->next;
//         }
//     }

//     if (worker == NULL) {
//         panic("failed to find available log_write worker");
//     }

//     __dispose_worker_data(worker);

//     log_write_worker_data_t *worker_data = mem->alloc(sizeof(log_write_worker_data_t));
//     worker_data->log = log;
    
//     size_t len = strlen(log->write_buffer); 
//     worker_data->msg = mem->alloc(sizeof(char) * (len + 1)); //include null terminator
//     strncpy(worker_data->msg, log->write_buffer, len);
//     worker_data->msg[len] = '\0';

//     worker->user_data = worker_data;
    
//     async_context_set_work_pending(log_async_context, worker);

//     // async_context_release_lock(log_async_context);
    
//     return CODE_SUCCESS;
// }

#endif