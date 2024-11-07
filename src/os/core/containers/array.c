#include "t3/containers/array.h"


array_t *array_alloc(len_t item_size, len_t item_count) {
    void *init_values = mem.alloc0(item_size * item_count);
    if (init_values == NULL) {
        error(CODE_ALLOC_FAIL, "failed to allocate array values");
        return NULL;
    }
    return array_create(DATATYPE_OBJECT, init_values, item_count);
}

array_t *array_create(datatype_t datatype, void **init_values, len_t init_count) {
    array_t *array = mem.alloc(sizeof(array_t));
    if (array == NULL) {
        error(CODE_ALLOC_FAIL, "failed to allocate array");
    }
    try(array_init(array, datatype, init_values, init_count));
    return array;
}

code_t array_init(array_t *self, datatype_t datatype, void **init_values, len_t init_count) {
    container_init(&self->base, CONTAINER_TYPE_ARRAY, ARRAY_ITEM_SIZE, false);
    self->datatype = datatype;
    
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

bool array_try_get(array_t *self, len_t index, void **out_value) {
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

index_t array_index_of(array_t *self, void *value) {
    for (container_size_tr i = 0; i < self->count; i++) {
        if (datatype_compare(self->datatype, self->base.items[i].value, value) == 0) {
            return i;
        }
    }
    return INDEX_NOT_FOUND;
}

void array_foreach(array_t *self, void (*callback)(void *_value, index_t _index, void *_args), void *args) {
    for (container_size_tr i = 0; i < self->count; i++) {
        callback(self->base.items[i].value, i, args);
    }
}


void array_dispose(array_t *self) {
    container_dispose(&self->base);
    self->count = 0;
}
