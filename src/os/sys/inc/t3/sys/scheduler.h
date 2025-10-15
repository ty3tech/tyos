#pragma once

#include "t3/sys/core.h"
#include "t3/sys/proc.h"
#include "t3/sys/task.h"
#include "t3/io/cpu.h"
#include "t3/containers/queue.h"
#include "t3/containers/pool.h"



#if OS_CAPS(SYS_SCHEDULER)

typedef struct __sys_scheduler sys_scheduler_t;

#define SYS_SCHEDULER_COUNT (BOARD_CPU_COUNT * BOARD_CPU_CORE_COUNT)
#define SYS_SCHEDULER_CURRENT (sys_scheduler_find_by_core_num(CPU_CORE_CURRENT_NUM))

#ifdef EVENT_COORDINATOR
#undef EVENT_COORDINATOR
#endif
#define EVENT_COORDINATOR (SYS_SCHEDULER_CURRENT->events)

#ifdef IRQ_EVENT_HANDLER
#undef IRQ_EVENT_HANDLER
#endif
#define IRQ_EVENT_HANDLER EVENT_COORDINATOR->enqueue_event

typedef enum {
    SYS_SCHEDULER_STATUS_UNINITIALIZED,
    SYS_SCHEDULER_STATUS_INITIALIZED,
    SYS_SCHEDULER_STATUS_IDLE,
    SYS_SCHEDULER_STATUS_SCHEDULING,
    SYS_SCHEDULER_STATUS_RUNNING_PROC,
    SYS_SCHEDULER_STATUS_PAUSED,
    SYS_SCHEDULER_STATUS_STOP_REQUESTED,
    SYS_SCHEDULER_STATUS_STOPPING,
    SYS_SCHEDULER_STATUS_STOPPED,
    SYS_SCHEDULER_STATUS_DISPOSED,
} sys_scheduler_status_t;

typedef struct __sys_scheduler {
    id8_t id;
    cpu_core_t *core;
    event_coordinator_t events;
    sys_scheduler_status_t status;
    code_t (*before_update)(sys_scheduler_t *self);
    code_t (*after_update)(sys_scheduler_t *self);
} sys_scheduler_t;


code_t sys_scheduler_init(sys_scheduler_t *self, cpu_core_t *core, 
    code_t (*before_update)(sys_scheduler_t *self), code_t (*after_update)(sys_scheduler_t *self));
code_t sys_scheduler_update(sys_scheduler_t *self);
code_t sys_scheduler_start(sys_scheduler_t *self);
code_t sys_scheduler_stop(sys_scheduler_t *self);
code_t sys_scheduler_stop_wait(sys_scheduler_t *self);
bool sys_scheduler_is_running(sys_scheduler_t *self);
sys_scheduler_t *sys_scheduler_find_by_core(cpu_core_t *core);
sys_scheduler_t *sys_scheduler_find_by_core_num(inst_num_t core_num);

#endif
