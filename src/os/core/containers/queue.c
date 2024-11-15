#include "t3/core.h"
#include "t3/containers/queue.h"


#define QUEUE_MIN_CAPACITY 4


code_t queue_init(queue_t *self, queue_create_args_t *args) {
    linklist_create_args_t base_args = LINKLIST_CREATE_ARGS_DEF();
    memccpy(base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
    base_args.auto_expand = args->auto_expand;
    base_args.init_capacity = maxu32(args->init_capacity, QUEUE_MIN_CAPACITY);
    base_args.mem = args->mem;
    base_args.type = LINKLIST_TYPE_QUEUE;

    return linklist_init(&self->base, &base_args);
}

code_t queue_enqueue(queue_t *self, void *value) {
    if_try(linklist_enqueue(&self->base, value, 0)) {
        self->count++;
        debug("queue_enqueue: enqueued item %p, count=%u", value, self->count);
    }
    return _os_code;
}

void *queue_dequeue(queue_t *self) {
    void *obj = linklist_dequeue(&self->base, NULL);
    if (obj != NULL) {
        self->count--;
        debug("queue_dequeue: dequeued item %p, count=%u", obj, self->count);
    }
    return obj;
}

void *queue_peek(queue_t *self) {
    return self->base.head == NULL ? NULL : self->base.head->base.value;
}

void queue_clear(queue_t *self) {
    linklist_clear(&self->base);
    self->count = 0;
}

void queue_dispose(queue_t *self) {
    linklist_dispose(&self->base);
}