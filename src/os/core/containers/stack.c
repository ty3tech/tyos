#include "t3/containers/stack.h"
#include "t3/core.h"


#define STACK_MIN_CAPACITY 4


code_t stack_init(stack_t *self, container_size_tr init_capacity, bool auto_expand) {
    linklist_inherit(&self->base, LINKLIST_TYPE_STACK, init_capacity, auto_expand);
    container_resize(&self->base.base, maxu32(init_capacity, STACK_MIN_CAPACITY));
    return CODE_SUCCESS;
}

code_t stack_push(stack_t *self, void *value) {
    if_try(linklist_push(&self->base, value, 0)) {
        self->count++;
    }
    return _os_code;
}

void *stack_pop(stack_t *self) {
    void *obj = linklist_pop(&self->base, NULL);
    if (obj != NULL) {
        self->count--;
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
