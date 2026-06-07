#include "t3/containers/arraylist.h"
#include "t3/core.h"
#include "t3/math.h"



#define MIN_ARRAYLIST_CAPACITY 4
#define ARRAYLIST_ITEM_SIZE sizeof(container_item_t)



static void *__arraylist_iterator_next(iterator_t *itr) {
    // Loop til we've hit end of entries array.
    arraylist_t *self = itr->container;
    container_size_t i = (container_size_t)itr->state;

    if (i >= self->count) {
        // use count as the iterator reference, not base capacity because arraylist
        // can have preallocated items that are not yet assigned and should not be iterated
        return iterator_end(itr);
    }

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

static code_t __arraylist_remove_item(container_t *container, void *item) {
    return arraylist_remove((arraylist_t*)container->impl, item);
}

static code_t __arraylist_get_iterator(container_t *container, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir) {
    arraylist_t *self = container->impl;
    iterator_init(itr, self, __arraylist_iterator_next, target, item_type, dir);
    if (dir == ITERATOR_DIR_FORWARD) {
        itr->state = (ptr_t)0;
    } else if (dir == ITERATOR_DIR_REVERSE) {
        itr->state = self->count > 0 ? (ptr_t)(self->count - 1) : (ptr_t)0;
    } else {
        return error(CODE_INVALID_ARGS, "unsupported iterator direction %d", dir);
    }
    return CODE_SUCCESS;
}

arraylist_t *arraylist_create(arraylist_config_t *args) {
    if (args->mem == NULL) {
        args->mem = mem;
    }
    arraylist_t *self = (arraylist_t*)args->mem->alloc(sizeof(arraylist_t));
    if (self == NULL) {
        return NULL;
    }
    code_t result = arraylist_init(self, args);
    if (result != CODE_SUCCESS) {
        args->mem->free(self);
        return NULL;
    }
    return self;
}

code_t arraylist_init(arraylist_t *self, arraylist_config_t *args) {
    if (args == NULL) {
        args = &ARRAYLIST_CONFIG();
    }
    
    self->datatype = args->item_type.datatype;
    self->count = 0;

    container_config_t base_args = CONTAINER_CONFIG();
    base_args.mem = args->mem;
#ifdef DEBUG
    MEMCCPY_FROM(args->mem, base_args.debug_name, debug_name_get(args), 0, sizeof(debug_name_t));
#endif
    base_args.init_capacity = maxu32(args->init_capacity, MIN_ARRAYLIST_CAPACITY);
    base_args.item_type = args->item_type;
    base_args.item_init = args->item_init;
    base_args.auto_expand = true;
    base_args.item_size = ARRAYLIST_ITEM_SIZE;
    base_args.container_type = CONTAINER_TYPE_ARRAYLIST;
    base_args.impl = self;
    base_args.get_iterator = __arraylist_get_iterator;
    base_args.remove_item = __arraylist_remove_item;
#if OS_CAPS(CORE_LOG)
    base_args.log = args->log;
    base_args.log_config = args->log_config;
#endif
    try_fail(container_init(&self->base, &base_args));

    if (self->base.capacity < base_args.init_capacity) {
        container_warn("%s: failed to fully prealloc arraylist, requested=%i, capacity=%i", 
            debug_name_get(&self->base), base_args.init_capacity, self->base.capacity);
    }
    
    // if (result >= 0) {
    //     self->count = result;
    // } else if (base_args.init_capacity > 0) {
    //     self->count = 0;
    //     return container_error(result, "%s: failed to init array", debug_name_get(&self->base));
    // }

    return CODE_SUCCESS;
}

bool arraylist_contains_value(arraylist_t *self, void *value) {
    for (container_size_tr i = 0; i < self->count; i++) {
        if (datatype_compare(self->datatype, container_get_value(&self->base, i), value) == 0) {
            return true;
        }
    }
    return false;
}

container_size_tr arraylist_remove_all(arraylist_t *self, void *value) {
    container_size_tr removed = 0;
    for (long i = self->count; i >= 0; i--) {
        if (datatype_compare(self->datatype, container_get_value(&self->base, i), value) == 0) {
            // Shift elements to the left to fill the gap
            for (container_size_tr j = i; j < self->count - 1; j++) {
                container_set_value(&self->base, j, container_get_value(&self->base, j + 1));
                // self->base.blocks.items[j] = self->base.blocks.items[j + 1];
            }
            self->count--;
            i++; // Revisit the same index after shifting elements
            removed++;
        }
    }
    return removed;
}

code_t arraylist_add(arraylist_t *self, void *value) {
    if (self->count >= self->base.capacity) {
        if (!has_all_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND)) {
            return error(CODE_INVALID_ACTION, "arraylist_add: container is full and cannot expand");
        }
        // validate(has_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND));

        try_fail(container_expand(&self->base, self->base.capacity < MIN_ARRAYLIST_CAPACITY ? 
            MIN_ARRAYLIST_CAPACITY : self->base.capacity));
    }
    container_set_value(&self->base, self->count++, value);
    // self->base.items[self->count++].value = value;
    container_debug("%s: item inserted at index %u, new count: %u", debug_name_get(&self->base), self->count - 1, self->count);
    return CODE_SUCCESS;
}

code_t arraylist_remove(arraylist_t *self, void *value) {
    index_t index = arraylist_index_of(self, value);
    if (index < 0) {
        return CODE_NOT_FOUND;
    }
    void *result = arraylist_remove_at(self, index);
    if (result == NULL) {
        return CODE_INDEX_OUT_OF_RANGE;
    }
    return CODE_SUCCESS;
}

void *arraylist_remove_at(arraylist_t *self, container_size_tr index) {
    if (index >= self->count) {
        error(CODE_INDEX_OUT_OF_RANGE, "index %u is out of range for %s with count %u", index, debug_name_get(&self->base), self->count);
        return NULL;
    }

    container_item_t *item = container_get_item(&self->base, index);
    void *value = item->value;
    
    if (item == NULL) {
        error(CODE_NOT_FOUND, "item not found at index %u in %s", index, debug_name_get(&self->base));
        return NULL; // Item not found
    }
    
    // Shift elements to the left to fill the gap
    if (self->count > 1) {
        for (container_size_tr i = index; i < self->count - 1; i++) {
            container_set_value(&self->base, i, container_get_value(&self->base, i + 1));
            // self->base.items[i] = self->base.items[i + 1];
        }
    }

    // clear the last item since all items have been shifted left
    container_set_value(&self->base, self->count, NULL);
    
    self->count--;
    return value;
}

len_t arraylist_clear(arraylist_t *self, bool dispose_values) {
    len_t count = self->count;
    for (len_t i = 0; i < count; i++) {
        if (dispose_values) {
            self->base.mem->try_free(container_get_value(&self->base, i));
        }
        container_item_reset(container_get_item(&self->base, i));
    }
    self->count = 0;
    return count;
}

void *arraylist_get(arraylist_t *self, container_size_tr index) {
    if (index >= self->count) {
        return NULL;
    }
    return container_get_value(&self->base, index);
}

index_t arraylist_index_of(arraylist_t *self, void *value) {
    for (container_size_tr i = 0; i < self->count; i++) {
        if (datatype_compare(self->datatype, container_get_value(&self->base, i), value) == 0) {
            return i;
        }
    }
    return INDEX_NOT_FOUND;
}

bool arraylist_contains(arraylist_t *self, void *value) {
    return arraylist_index_of(self, value) >= INDEX_VALID;
}

void arraylist_foreach(arraylist_t *self, void (*callback)(void *_value, index_t _index, void *_args), void *args) {
    for (container_size_tr i = 0; i < self->count; i++) {
        container_item_t *item = container_get_item(&self->base, i);

        if (item != NULL) {
            // TODO: allow NULL values to be passed to the callback?
            // they can be legitimately used in some cases...
            callback(item->value, i, args);
        }
    }
}

void arraylist_dispose(arraylist_t *self) {
    container_dispose(&self->base);
}
