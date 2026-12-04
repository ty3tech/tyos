

#include "t3/sys/thread.h"
#include "t3/sys/kernel.h"


#if OS_CAPS(SYS_THREAD)


#if BOARD_MULTICORE
    thread_scheduler_t schedulers[BOARD_CPU_COUNT] = {0};
    thread_t *current_threads[BOARD_CPU_COUNT] = {0};
#else
    thread_scheduler_t scheduler = {0};
    thread_t *current_thread = NULL;
#endif


static idgen_t __thread_idgen = { .__next_id = 1 };




/*
 * Task control block.  A task control block (TCB) is allocated for each task,
 * and stores task state information, including a pointer to the task's context
 * (the task's run time environment, including register values)
 */
// typedef struct tskTaskControlBlock       /* The old naming convention is used to prevent breaking kernel aware debuggers. */
// {
//     StackType_t * pxTopOfStack; /**< Points to the location of the last item placed on the tasks stack.  THIS MUST BE THE FIRST MEMBER OF THE TCB STRUCT. */

//     #if ( portUSING_MPU_WRAPPERS == 1 )
//         xMPU_SETTINGS xMPUSettings; /**< The MPU settings are defined as part of the port layer.  THIS MUST BE THE SECOND MEMBER OF THE TCB STRUCT. */
//     #endif

//     #if ( configUSE_CORE_AFFINITY == 1 ) && ( configNUMBER_OF_CORES > 1 )
//         UBaseType_t uxCoreAffinityMask; /**< Used to link the task to certain cores.  UBaseType_t must have greater than or equal to the number of bits as configNUMBER_OF_CORES. */
//     #endif

//     ListItem_t xStateListItem;                  /**< The list that the state list item of a task is reference from denotes the state of that task (Ready, Blocked, Suspended ). */
//     ListItem_t xEventListItem;                  /**< Used to reference a task from an event list. */
//     UBaseType_t uxPriority;                     /**< The priority of the task.  0 is the lowest priority. */
//     StackType_t * pxStack;                      /**< Points to the start of the stack. */
//     #if ( configNUMBER_OF_CORES > 1 )
//         BaseType_t xTaskRunState;      /**< Used to identify the core the task is running on, if the task is running. Otherwise, identifies the task's state - not running or yielding. */
//         UBaseType_t uxTaskAttributes;           /**< Task's attributes - currently used to identify the idle tasks. */
//     #endif
//     char pcTaskName[ configMAX_TASK_NAME_LEN ]; /**< Descriptive name given to the task when created.  Facilitates debugging only. */

//     #if ( configUSE_TASK_PREEMPTION_DISABLE == 1 )
//         BaseType_t xPreemptionDisable; /**< Used to prevent the task from being preempted. */
//     #endif

//     #if ( ( portSTACK_GROWTH > 0 ) || ( configRECORD_STACK_HIGH_ADDRESS == 1 ) )
//         StackType_t * pxEndOfStack; /**< Points to the highest valid address for the stack. */
//     #endif

//     #if ( portCRITICAL_NESTING_IN_TCB == 1 )
//         UBaseType_t uxCriticalNesting; /**< Holds the critical section nesting depth for ports that do not maintain their own count in the port layer. */
//     #endif

//     #if ( configUSE_TRACE_FACILITY == 1 )
//         UBaseType_t uxTCBNumber;  /**< Stores a number that increments each time a TCB is created.  It allows debuggers to determine when a task has been deleted and then recreated. */
//         UBaseType_t uxTaskNumber; /**< Stores a number specifically for use by third party trace code. */
//     #endif

//     #if ( configUSE_MUTEXES == 1 )
//         UBaseType_t uxBasePriority; /**< The priority last assigned to the task - used by the priority inheritance mechanism. */
//         UBaseType_t uxMutexesHeld;
//     #endif

//     #if ( configUSE_APPLICATION_TASK_TAG == 1 )
//         TaskHookFunction_t pxTaskTag;
//     #endif

//     #if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS > 0 )
//         void * pvThreadLocalStoragePointers[ configNUM_THREAD_LOCAL_STORAGE_POINTERS ];
//     #endif

//     #if ( configGENERATE_RUN_TIME_STATS == 1 )
//         configRUN_TIME_COUNTER_TYPE ulRunTimeCounter; /**< Stores the amount of time the task has spent in the Running state. */
//     #endif

//     #if ( configUSE_C_RUNTIME_TLS_SUPPORT == 1 )
//         configTLS_BLOCK_TYPE xTLSBlock; /**< Memory block used as Thread Local Storage (TLS) Block for the task. */
//     #endif

//     #if ( configUSE_TASK_NOTIFICATIONS == 1 )
//         uint32_t ulNotifiedValue[ configTASK_NOTIFICATION_ARRAY_ENTRIES ];
//         uint8_t ucNotifyState[ configTASK_NOTIFICATION_ARRAY_ENTRIES ];
//     #endif

//     /* See the comments in FreeRTOS.h with the definition of
//      * tskSTATIC_AND_DYNAMIC_ALLOCATION_POSSIBLE. */
//     #if ( tskSTATIC_AND_DYNAMIC_ALLOCATION_POSSIBLE != 0 )
//         uint8_t ucStaticallyAllocated; /**< Set to pdTRUE if the task is a statically allocated to ensure no attempt is made to free the memory. */
//     #endif

//     #if ( INCLUDE_xTaskAbortDelay == 1 )
//         uint8_t ucDelayAborted;
//     #endif

//     #if ( configUSE_POSIX_ERRNO == 1 )
//         int iTaskErrno;
//     #endif
// } tskTCB;



static void __thread_init(thread_t *self) {
    self->id = idgen_next(&__thread_idgen);
    self->priority = THREAD_PRIORITY_MIN;
    self->proc = NULL;
    self->irq = NULL;
    self->work_queue = NULL;
    self->current_work_item = NULL;
    self->status = THREAD_STATUS_INIT;
}

static void __thread_assign(thread_t *self, priority_t priority, proc_t *proc, irq_t *irq) {
    self->priority = priority;
    self->proc = proc;
    self->irq = irq;
    self->status = THREAD_STATUS_READY;
}

thread_scheduler_t *thread_scheduler_current() {
    inst_num_t core_num = cpu_get_current_core_num();
    return &schedulers[core_num];
}

static void __thread_scheduler_init(thread_scheduler_t *self, len_t init_thread_count) {
    self->threads = NULL;
    self->current_thread = NULL;
    self->thread_count = init_thread_count;

    if (self->thread_count > 0) {
        self->threads = mem->alloc(sizeof(thread_t) * init_thread_count);

        for (int i = 0; i < self->thread_count; i++) {
            __thread_init(&self->threads[i]);
        }
    }
}

code_t thread_schedulers_init() {
    for (int i = 0; i < BOARD_CPU_COUNT; i++) {
        __thread_scheduler_init(&schedulers[i], 1);
    }

    return CODE_SUCCESS;
}

bool thread_scheduler_update(thread_scheduler_t *self) {
    if (self->current_thread == NULL) {
        for (int i = 0; i < self->thread_count; i++) {
            if (self->threads[i].status == THREAD_STATUS_READY) {
                self->current_thread = &self->threads[i];
                self->current_thread->status = THREAD_STATUS_STARTING;
            }
        }
    }
}


static thread_t *__thread_scheduler_get_or_make_thread() {
    thread_scheduler_t *sched = thread_scheduler_current();
    for (int i = 0; i < sched->thread_count; i++) {
        if (sched->threads[i].status == THREAD_STATUS_INIT) {
            return &sched->threads[i];
        }
    }
    thread_t *new_threads = mem->realloc(sched->threads, sizeof(thread_t) * (sched->thread_count + 1));
    if (new_threads == NULL) {
        return NULL;
    }
    sched->threads = new_threads;
    sched->thread_count++;
    return &sched->threads[sched->thread_count - 1];
}

thread_t *thread_create(priority_t priority, proc_t *proc, irq_t *irq) {
    thread_t *thread = __thread_scheduler_get_or_make_thread();
    __thread_assign(thread, priority, proc, irq);

    return thread;
}



static void __thread_work_item_init(thread_task_t *self) {
    self->args = NULL;
    self->work_handler = NULL;
    self->next = NULL;
}

static bool __thread_work_item_is_empty(thread_task_t *self) {
    return self->args == NULL && self->work_handler == NULL && self->next == NULL;
}

code_t thread_enqueue_work_item(thread_t *self, void(*work_handler_t)(void *args), void *args) {
    thread_task_t *item = NULL;
    thread_task_t *prev = self->work_queue;

    while (prev != NULL) {
        if (__thread_work_item_is_empty(prev)) {
            item = prev;
            break;
        }

        prev = prev->next;
    }

    if (item == NULL) {
        thread_task_t *item = mem->alloc(sizeof(thread_task_t));
    }

    item->args = args;
    item->work_handler = work_handler_t;

    if (prev == NULL) {
        item->next = NULL;
        self->work_queue = item;
    } else {
        thread_task_t *item = mem->alloc(sizeof(thread_task_t));
        item->args = args;
        item->work_handler = work_handler_t;
        item->next = NULL;
        prev->next = item;
    }

    if (self->current_work_item == NULL) {
        self->current_work_item = item;
    }

    return CODE_SUCCESS;
}

thread_t *thread_current() {
    inst_num_t core_num = cpu_get_current_core_num();
    // return __current_threads[core_num];
    return schedulers[core_num].current_thread;
}

thread_t **threads_current() {
    return current_threads;
}

void thread_dispose(thread_t *self) {
    self->status = THREAD_STATUS_INIT;
    self->priority = THREAD_PRIORITY_MIN;
    self->proc = NULL;
    self->irq = NULL;
    self->work_queue = NULL;
    self->current_work_item = NULL;
}


#endif