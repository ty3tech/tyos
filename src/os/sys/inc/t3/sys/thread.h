#pragma once


#include "t3/sys/core.h"
#include "t3/sys/proc.h"
#include "t3/io/irq.h"


typedef id32_t thread_id_t;
typedef unsigned short priority_t;
typedef void(*thread_work_handler_t)(void *args);

typedef enum {
    THREAD_STATUS_INIT,
    THREAD_STATUS_READY,
    THREAD_STATUS_STARTING,
    THREAD_STATUS_RUNNING,
    THREAD_STATUS_PAUSED,
    THREAD_STATUS_SLEEPING,
    THREAD_STATUS_IDLE,
    THREAD_STATUS_STOP_REQUESTED,
    THREAD_STATUS_STOPPING,
    THREAD_STATUS_STOPPED,
} thread_status_t;

typedef struct __thread_work_item {
    void *args;
    thread_work_handler_t work_handler;
    struct __thread_work_item *next;
} thread_work_item_t;

typedef struct {
    proc_t *proc;
    thread_id_t id;
    priority_t priority;
    thread_status_t status;
    irq_t *irq;
    thread_work_item_t *work_queue;
    thread_work_item_t *current_work_item;
    void *state;
} thread_t;





void thread_init(thread_t *self, priority_t priority, proc_t *proc, irq_t *irq);
code_t thread_enqueue_work_item(thread_t *self, void(*work_handler_t)(void *args), void *args);
thread_t *thread_current();