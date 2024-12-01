#include "t3/containers/stack.h"
#include "t3/core.h"
#include <t3/math.h>


#define STACK_MIN_CAPACITY 4

#define __CONTAINER_LOG_REVERT CONTAINER_LOG
#undef CONTAINER_LOG
#define CONTAINER_LOG self->base.base.log

code_t stack_init(stack_t *self, stack_create_args_t *args) {
    linklist_create_args_t base_args = LINKLIST_CREATE_ARGS_DEF();
    memccpy(base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
    base_args.auto_expand = args->auto_expand;
    base_args.init_capacity = maxu32(args->init_capacity, STACK_MIN_CAPACITY);
    base_args.mem = args->mem;
    base_args.type = LINKLIST_TYPE_STACK;
    base_args.log_config = args->log_config;
    
    return linklist_init(&self->base, &base_args);
}

code_t stack_push(stack_t *self, void *value) {
    if_try(linklist_push(&self->base, value, 0)) {
        self->count++;
        container_debug("stack_push: pushed item %p, count=%u", value, self->count);
    }
    return _os_code;
}

void *stack_pop(stack_t *self) {
    void *obj = linklist_pop(&self->base, NULL);
    if (obj != NULL) {
        self->count--;
        container_debug("stack_pop: popped item %p, count=%u", obj, self->count);
    }
    return obj;
}

void *stack_peek(stack_t *self) {
    return self->base.tail == NULL ? NULL : self->base.tail->base.value;
}

void stack_clear(stack_t *self) {
    linklist_clear(&self->base);
    self->count = 0;
}

void stack_dispose(stack_t *self) {
    linklist_dispose(&self->base);
}

#undef CONTAINER_LOG
#define CONTAINER_LOG __CONTAINER_LOG_REVERT
#undef __CONTAINER_LOG_REVERT
