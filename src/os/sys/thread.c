#include "t3/sys/thread.h"
#include "t3/sys/os.h"


static thread_scheduler_t __schedulers[BOARD_CPU_COUNT];

static idgen_t __thread_idgen = { .__next_id = 1 };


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
    inst_num_t core_num = cpu_get_core_num();
    return &__schedulers[core_num];
}

static void __thread_scheduler_init(thread_scheduler_t *self, len_t init_thread_count) {
    self->threads = NULL;
    self->current_thread = NULL;
    self->thread_count = init_thread_count;

    if (self->thread_count > 0) {
        self->threads = talloc(sizeof(thread_t) * init_thread_count);

        for (int i = 0; i < self->thread_count; i++) {
            __thread_init(&self->threads[i]);
        }
    }
}

code_t thread_schedulers_init() {
    for (int i = 0; i < BOARD_CPU_COUNT; i++) {
        __thread_scheduler_init(&__schedulers[i], 1);
    }

    return CODE_SUCCESS;
}

void *thread_scheduler_update(thread_scheduler_t *self) {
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
    thread_t *new_threads = trealloc(sched->threads, sizeof(thread_t) * (sched->thread_count + 1));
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



static void __thread_work_item_init(thread_work_item_t *self) {
    self->args = NULL;
    self->work_handler = NULL;
    self->next = NULL;
}

static bool __thread_work_item_is_empty(thread_work_item_t *self) {
    return self->args == NULL && self->work_handler == NULL && self->next == NULL;
}

code_t thread_enqueue_work_item(thread_t *self, void(*work_handler_t)(void *args), void *args) {
    thread_work_item_t *item = NULL;
    thread_work_item_t *prev = self->work_queue;

    while (prev != NULL) {
        if (__thread_work_item_is_empty(prev)) {
            item = prev;
            break;
        }

        prev = prev->next;
    }

    if (item == NULL) {
        thread_work_item_t *item = talloc(sizeof(thread_work_item_t));
    }

    item->args = args;
    item->work_handler = work_handler_t;

    if (prev == NULL) {
        item->next = NULL;
        self->work_queue = item;
    } else {
        thread_work_item_t *item = talloc(sizeof(thread_work_item_t));
        item->args = args;
        item->work_handler = work_handler_t;
        item->next = NULL;
        prev->next = item;
    }

    if (self->current_work_item == NULL) {
        self->current_work_item = item;
    }
}

thread_t *thread_current() {
    inst_num_t core_num = cpu_get_core_num();
    return __schedulers[core_num].current_thread;
}

void thread_dispose(thread_t *self) {
    self->status = THREAD_STATUS_INIT;
    self->priority = THREAD_PRIORITY_MIN;
    self->proc = NULL;
    self->irq = NULL;
    self->work_queue = NULL;
    self->current_work_item = NULL;
}

