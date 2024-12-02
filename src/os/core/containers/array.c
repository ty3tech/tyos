#include "t3/containers/array.h"


#define ARRAYLIST_ITEM_SIZE sizeof(container_item_t)


array_t *array_create(array_create_args_t *args) {
    if (args->mem == NULL) {
        args->mem = mem;
    }
    array_t *array = args->mem->alloc(sizeof(array_t));
    if (array == NULL) {
        error(CODE_ALLOC_FAIL, "failed to allocate array");
    }
    try(array_init(array, args));
    return array;
}

code_t array_init(array_t *self, array_create_args_t *args) {
    self->item_type = args->item_type;

    container_create_args_t base_args = CONTAINER_CREATE_ARGS_DEF();
    memccpy(base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
    base_args.item_init = args->item_init;
    base_args.item_type = args->item_type;
    base_args.init_capacity = args->capacity;
    base_args.container_type = CONTAINER_TYPE_ARRAY;
    base_args.item_size = ARRAY_ITEM_SIZE;
    base_args.auto_expand = false;
    base_args.mem = args->mem;
    base_args.log_config = args->log_config;

    int result = container_init(&self->base, &base_args);
    // TODO: does count reflect the capacity of the array? or the number if items that have been set??
    // if this is items set, we need to track which items are set with a flag

    if (result >= 0) {
        self->count = result;
    } else {
        return container_error(result, "failed to init array");
    }
    
    return CODE_SUCCESS;
}

len_t array_get_count(array_t *self) {
    return self->count;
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
        return container_error(result, "failed to resize array");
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
        if (datatype_compare(self->item_type.datatype, self->base.items[i].value, value) == 0) {
            return i;
        }
    }
    return INDEX_NOT_FOUND;
}

bool array_contains(array_t *self, void *value) {
    return array_index_of(self, value) != INDEX_NOT_FOUND;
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
