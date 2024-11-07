#include "t3/core.h"
#include "t3/containers/queue.h"


#define QUEUE_MIN_CAPACITY 4


code_t queue_init(queue_t *self, container_size_tr init_capacity, bool auto_expand) {
    linklist_inherit(&self->base, LINKLIST_TYPE_QUEUE, init_capacity, auto_expand);
    container_resize(&self->base.base, maxu32(init_capacity, QUEUE_MIN_CAPACITY));
    return CODE_SUCCESS;
}

code_t queue_enqueue(queue_t *self, void *value) {
    if_try(linklist_enqueue(&self->base, value, 0)) {
        self->count++;
    }
    return _os_code;
}

void *queue_dequeue(queue_t *self) {
    void *obj = linklist_dequeue(&self->base, NULL);
    if (obj != NULL) {
        self->count--;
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