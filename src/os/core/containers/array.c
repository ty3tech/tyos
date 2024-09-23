#include "t3/containers/array.h"


#define ARRAY_ITEM_SIZE sizeof(container_item_t)


code_t array_init(array_t *self, void **init_values, len_t init_count) {
    container_init(&self->base, ARRAY_ITEM_SIZE, false);
    
    if (init_count > 0) {
        container_expand(&self->base, init_count);
        for (len_t i = 0; i < init_count; i++) {
            self->base.items[i].value = init_values[i];
        }
    }

    self->count = init_count;

    return CODE_SUCCESS;
}

void *array_get(array_t *self, len_t index) {
    if (index < self->count) {
        return self->base.items[index].value;
    }
    return NULL;
}

bool *array_try_get(array_t *self, len_t index, void **out_value) {
    if (index < self->count) {
        *out_value = self->base.items[index].value;
        return true;
    }
    return CODE_INDEX_OUT_OF_RANGE;
}

code_t array_set(array_t *self, len_t index, void *value) {
    if (index < self->count) {
        self->base.items[index].value = value;
        return CODE_SUCCESS;
    }
    return CODE_INDEX_OUT_OF_RANGE;
}

code_t array_resize(array_t *self, len_t new_count) {
    code_t result = container_resize(&self->base, new_count);
    if (FAILURE) {
        return error(result, "failed to resize array");
    } else {
        self->count = new_count;
        return CODE_SUCCESS;
    }
}

array_t *array_slice(array_t *self, len_t slices[]) {
    // TODO: size array into 2 or more segments and return
    // TODO: does this affect the original array? or return copies?
    return NULL;
}

void array_dispose(array_t *self) {
    container_dispose(&self->base);
    self->count = 0;
}