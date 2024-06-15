#include "t3/sys/thread.h"
#include "t3/sys/os.h"


static thread_t *__all_threads = NULL;

static idgen_t __thread_idgen = { .__next_id = 1 };

void thread_init(thread_t *self, priority_t priority, proc_t *proc, irq_t *irq) {
    self->id = idgen_next_id(&__thread_idgen);
    self->priority = priority;
    self->proc = proc;
    self->irq = irq;
    self->work_queue = NULL;
    self->current_work_item = NULL;
    self->status = THREAD_STATUS_INIT;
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
    
}