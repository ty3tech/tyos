#include "t3/containers/arraylist.h"
#include "t3/core.h"
#include "t3/math.h"



#define MIN_ARRAYLIST_CAPACITY 4
#define ARRAYLIST_ITEM_SIZE sizeof(container_item_t)


arraylist_t *arraylist_create(arraylist_create_args_t *args) {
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

code_t arraylist_init(arraylist_t *self, arraylist_create_args_t *args) {
    self->datatype = args->item_type.datatype;

    container_create_args_t base_args = CONTAINER_CREATE_ARGS_DEF();
    memccpy(base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
    base_args.init_capacity = maxu32(args->init_capacity, MIN_ARRAYLIST_CAPACITY);
    base_args.item_type = args->item_type;
    base_args.item_init = args->item_init;
    base_args.auto_expand = true;
    base_args.item_size = ARRAYLIST_ITEM_SIZE;
    base_args.mem = args->mem;
    base_args.container_type = CONTAINER_TYPE_ARRAYLIST;
    base_args.log_config = args->log_config;
    
    int result = container_init(&self->base, &base_args);

    if (result >= 0) {
        self->count = result;
    } else if (base_args.init_capacity > 0) {
        self->count = 0;
        return container_error(result, "%s: failed to init array", debug_name_get(&self->base));
    }

    return CODE_SUCCESS;
}

bool arraylist_contains_value(arraylist_t *self, void *value) {
    for (container_size_tr i = 0; i < self->count; i++) {
        if (datatype_compare(self->datatype, self->base.items + (i * self->base.item_size), value) == 0) {
            return true;
        }
    }
    return false;
}

container_size_tr arraylist_remove_all(arraylist_t *self, void *value) {
    container_size_tr removed = 0;
    for (long i = self->count; i >= 0; i--) {
        if (datatype_compare(self->datatype, self->base.items[i].value, value) == 0) {
            // Shift elements to the left to fill the gap
            for (container_size_tr j = i; j < self->count - 1; j++) {
                self->base.items[j] = self->base.items[j + 1];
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
        validate(has_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND));

        container_resize(&self->base, self->base.capacity < MIN_ARRAYLIST_CAPACITY ? 
            (MIN_ARRAYLIST_CAPACITY - self->base.capacity) : self->base.capacity * 2);
    }

    self->base.items[self->count++].value = value;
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
        return NULL;
    }
    void *value = self->base.items[index].value;
    
    // Shift elements to the left to fill the gap
    if (self->count > 1) {
        for (container_size_tr i = index; i < self->count - 1; i++) {
            self->base.items[i] = self->base.items[i + 1];
        }
    } else {
        self->base.items[index].value = NULL;
    }
    self->count--;
    return value;
}

void *arraylist_get(arraylist_t *self, container_size_tr index) {
    if (index >= self->count) {
        return NULL;
    }
    return self->base.items[index].value;
}

index_t arraylist_index_of(arraylist_t *self, void *value) {
    for (container_size_tr i = 0; i < self->count; i++) {
        if (datatype_compare(self->datatype, self->base.items[i].value, value) == 0) {
            return i;
        }
    }
    return INDEX_NOT_FOUND;
}

void arraylist_foreach(arraylist_t *self, void (*callback)(void *_value, index_t _index, void *_args), void *args) {
    for (container_size_tr i = 0; i < self->count; i++) {
        callback(self->base.items[i].value, i, args);
    }
}

void arraylist_dispose(arraylist_t *self) {
    container_dispose(&self->base);
}
