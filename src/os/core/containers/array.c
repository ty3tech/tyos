#include "t3/containers/array.h"


#define ARRAYLIST_ITEM_SIZE sizeof(container_item_t)


static void *__array_iterator_next(iterator_t *itr) {
    // Loop til we've hit end of entries array.
    array_t *self = itr->container;
    container_size_t i = (container_size_t)itr->state;
    container_item_t *item = NULL;

    if (itr->dir == ITERATOR_DIR_FORWARD) {
        if ((i < self->count && itr->item_type != ITERATOR_ITEM_TYPE_INACTIVE) ||
            (i < self->base.capacity)) {
            itr->state = (ptr_t)(i + 1);
            item = container_get_item(&self->base, i);
        }
    } else if (itr->dir == ITERATOR_DIR_REVERSE) {
        if ((i > 0 && itr->item_type != ITERATOR_ITEM_TYPE_INACTIVE) ||
            (i < self->base.capacity)) {
            itr->state = (ptr_t)(i - 1);
            item = container_get_item(&self->base, i);
        }
    } else {
        error(CODE_INVALID_ARGS, "unsupported iterator direction %d", itr->dir);
    }

    if (item != NULL) {
        if (itr->target == ITERATOR_TARGET_CONTAINER_ITEM) {
            return item;
        } else if (itr->target == ITERATOR_TARGET_ITEM_INDEX) {
            return (ptr_t)i;
        } else if (itr->target == ITERATOR_TARGET_ITEM_VALUE) {
            return item->value;
        }
    } else {
        return iterator_end(itr);
    }
}

static code_t __array_get_iterator(container_t *container, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir) {
    array_t *self = container->impl;
    iterator_init(itr, container->impl, __array_iterator_next, target, item_type, dir);
    if (dir == ITERATOR_DIR_FORWARD) {
        itr->state = (ptr_t)0;
    } else if (dir == ITERATOR_DIR_REVERSE) {
        itr->state = (ptr_t)(self->count - 1);
    } else {
        return error(CODE_INVALID_ARGS, "unsupported iterator direction %d", dir);
    }
    return CODE_SUCCESS;
}

static code_t __array_remove_item(container_t *container, void *item) {
    return array_remove_item((array_t*)container->impl, item);
}

array_t *array_create(array_config_t *args) {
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

code_t array_init(array_t *self, array_config_t *args) {
    self->item_type = args->item_type;
    self->count = 0;

    container_config_t base_args = CONTAINER_CONFIG();
    base_args.mem = args->mem;
#ifdef DEBUG
    args->mem->ccpy(base_args.debug_name, debug_name_get(args), 0, sizeof(debug_name_t));
#endif
    base_args.item_init = args->item_init;
    base_args.item_type = args->item_type;
    base_args.init_capacity = args->capacity;
    base_args.container_type = CONTAINER_TYPE_ARRAY;
    base_args.item_size = ARRAY_ITEM_SIZE;
    base_args.auto_expand = false;
    base_args.impl = self;
    base_args.get_iterator = __array_get_iterator;
    base_args.remove_item = __array_remove_item;
#if OS_CAPS(CORE_LOG)
    base_args.log = args->log;
    base_args.log_config = args->log_config;
#endif

    try_fail(container_init(&self->base, &base_args));
    // TODO: does count reflect the capacity of the array? or the number if items that have been set??
    // if this is items set, we need to track which items are set with a flag

    if (self->base.capacity < base_args.init_capacity) {
        container_warn("%s: failed to fully prealloc array, requested=%i, capacity=%i", 
            debug_name_get(&self->base), base_args.init_capacity, self->base.capacity);
    }
    
    return CODE_SUCCESS;
}

len_t array_get_count(array_t *self) {
    return self->count;
}

void *array_get(array_t *self, len_t index) {
    if (index < self->count) {
        return container_get_value(&self->base, index);
    }
    return NULL;
}

bool array_try_get(array_t *self, len_t index, void **out_value) {
    if (index < self->count) {
        *out_value = container_get_value(&self->base, index);
        return true;
    }
    return CODE_INDEX_OUT_OF_RANGE;
}

code_t array_set(array_t *self, len_t index, void *value) {
    if (index < self->count) {
        container_set_value(&self->base, index, value);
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
        if (datatype_compare(self->item_type.datatype, container_get_value(&self->base, i), value) == 0) {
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
        callback(container_get_value(&self->base, i), i, args);
    }
}

code_t array_remove_item(array_t *self, void *item) {
    index_t ix = array_index_of(self, item);

    if (ix >= 0) {
        // shift all elements after the removed element 
        for (int i = (ix + 1); i < self->count; i++) {
            array_set(self, ix - 1, array_get(self, ix));
        }
        code_t result = container_resize(&self->base, self->count - 1);
        return result;
    } else {
        return CODE_NOT_FOUND;
    }
}

void array_dispose(array_t *self) {
    container_dispose(&self->base);
    self->count = 0;
}

