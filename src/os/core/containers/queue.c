#include "t3/core.h"
#include "t3/containers/queue.h"


#define MIN_QUEUE_CAPACITY 4


code_t queue_init(queue_t *self, datatype_t datatype, container_size_tr init_capacity, bool auto_expand) {
    linklist_init(&self->base, init_capacity, auto_expand);
    container_expand(&self->base.base, maxu32(init_capacity, MIN_QUEUE_CAPACITY));
    return CODE_SUCCESS;
}

code_t queue_enqueue(queue_t *self, void *value) {
    return linklist_enqueue(&self->base, value, 0);
}

void *queue_dequeue(queue_t *self) {
    return linklist_dequeue(&self->base, NULL);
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