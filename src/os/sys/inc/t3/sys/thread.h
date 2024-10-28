#pragma once


#include "t3/sys/core.h"
#include "t3/sys/proc.h"
#include "t3/io/irq.h"


#if OS_CAPS(SYS_THREAD)


// TODO: use irq priority numbering? or 0=lowest, 255=highest?
#define THREAD_PRIORITY_MAX 0
#define THREAD_PRIORITY_MIN 255

typedef id32_t thread_id_t;
typedef void(*thread_task_handler_t)(void *args);


typedef struct {
    ticks_t start;
    id32_t id;
    void *impl;
} task_t;   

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
    ticks_t enqueued;
    thread_task_handler_t work_handler;
    struct __thread_work_item *next;
} thread_task_t;

typedef struct {
    ticks_t last_run;
    ticks_t run_interval;
    ticks_t sleep_interval;
} thread_schedule_t;


typedef struct {
    proc_t *proc;
    thread_id_t id;
    priority_t priority;
    thread_status_t status;
    thread_schedule_t schedule;
    irq_t *irq;
    ticks_t last_run;
    thread_task_t *work_queue;
    thread_task_t *current_work_item;
    void *state;
} thread_t;


typedef struct {
    thread_t *threads;
    len_t thread_count;
    thread_t *current_thread;
} thread_scheduler_t;


#if BOARD_MULTICORE
    extern thread_scheduler_t schedulers[BOARD_CPU_COUNT];
    extern thread_t *current_threads[BOARD_CPU_COUNT];
#else
    extern thread_scheduler_t scheduler;
    extern thread_t *current_thread;
#endif


code_t thread_schedulers_init();
// void thread_scheduler_init(thread_scheduler_t *self, len_t init_thread_count);
thread_t *thread_scheduler_create_thread(thread_scheduler_t *self, priority_t priority, proc_t *proc, irq_t *irq);
thread_scheduler_t *thread_scheduler_current();
bool thread_scheduler_update(thread_scheduler_t *self);

thread_t *thread_create(priority_t priority, proc_t *proc, irq_t *irq);
void thread_init(thread_t *self, priority_t priority, proc_t *proc, irq_t *irq);
code_t thread_enqueue_work_item(thread_t *self, void(*work_handler_t)(void *args), void *args);
void thread_sleep(thread_t *self, ticks_t ticks);
thread_t *thread_current();

#define CURRENT_THREAD thread_current()


#endif