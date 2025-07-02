#include "t3/core.h"
#include "t3/math.h"
#include "t3/containers/queue.h"


#define QUEUE_MIN_CAPACITY 4

#define __CONTAINER_LOG_REVERT CONTAINER_LOG
#undef CONTAINER_LOG
#define CONTAINER_LOG self->base.base.log


code_t queue_init(queue_t *self, queue_config_t *args) {
    linklist_config_t base_args = LINKLIST_CONFIG();
#ifdef DEBUG
    mem->ccpy(base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
#endif
    base_args.auto_expand = args->auto_expand;
    base_args.init_capacity = maxu32(args->init_capacity, QUEUE_MIN_CAPACITY);
    base_args.mem = args->mem;
    base_args.type = LINKLIST_TYPE_QUEUE;
#if OS_CAPS(CORE_LOG)
    base_args.log = args->log;
    base_args.log_config = args->log_config;
#endif

    return linklist_init(&self->base, &base_args);
}

code_t queue_enqueue(queue_t *self, void *value) {
    if_try(linklist_enqueue(&self->base, value, 0)) {
        self->count++;
        container_debug("queue_enqueue: enqueued item %p, count=%u", value, self->count);
    }
    return _os_code;
}

void *queue_dequeue(queue_t *self) {
    void *obj = linklist_dequeue(&self->base, NULL);
    if (obj != NULL) {
        self->count--;
        container_debug("queue_dequeue: dequeued item %p, count=%u", obj, self->count);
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


#undef CONTAINER_LOG
#define CONTAINER_LOG __CONTAINER_LOG_REVERT
#undef __CONTAINER_LOG_REVERT
