#pragma once


#include "t3/sys/core.h"
#include "t3/sys/proc.h"
#include "t3/io/irq.h"


typedef id32_t thread_id_t;
typedef unsigned short priority_t;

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

typedef struct {
    proc_t *proc;
    thread_id_t id;
    priority_t priority;
    void *state;
    void (*func)(void*);
} thread_t;
