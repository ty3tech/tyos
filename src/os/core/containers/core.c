#include "t3/containers/core.h"
#include "t3/math.h"


IDGEN_CREATE(container);


static char *__container_types[] = {
    "container",
    "array",
    "arraylist",
    "linklist",
    "stack",
    "queue",
    "pool",
    "hashtable",
    "custom"
};


void container_init(container_t *self, container_type_t type, mlen_t item_size, bool auto_expand) {
    self->id = idgen_next(&__container_ids);

    if (type > CONTAINER_TYPE_CUSTOM) {
        type = CONTAINER_TYPE_CUSTOM;
    }
    
    void *name_end = memccpy(self->debug_name, __container_types[type], 0, sizeof(self->debug_name));
    // strncpy(self->debug_name, __CONTAINER_PREFIX, sizeof(self->debug_name));
    itoa(self->id, name_end - 1, 10);
    self->item_size = item_size;
    self->capacity = 0;
    self->flags = 0;
    self->items = NULL;
    idgen_init(&self->idgen, 1);
    self->mem = &mem;
    set_flags(self->flags, CONTAINER_FLAG_AUTO_EXPAND, auto_expand);
}

bool container_is_initialized(container_t *self) {
    // TODO: better check here? maybe an explicit flag?
    return self->item_size > 0;
}

void container_item_reset(container_item_t *item) {
    item->value = NULL;
    item->flags = 0;
}

void container_item_init(container_item_t *item, void *container, void *value) {
    container_item_reset(item);
    item->container = container;
    item->value = value;
    item->id = idgen_next(&item->container->idgen);
}

code_t container_expand(container_t *self, container_size_tr add_capacity) {
    if (self->capacity == 0 || has_flags(self->flags, CONTAINER_FLAG_AUTO_EXPAND)) {
        if (add_capacity == 0) {
            add_capacity = self->capacity * 2;
        }

        validate(add_capacity > 0);

        return container_resize(self, self->capacity + add_capacity);
    } else {
        return CODE_READ_ONLY;
    }
}

// returns true if the operation was successful and the size of the items storage changed.
code_t container_resize(container_t *self, container_size_tr new_capacity) {
    container_size_tr prev_capacity = self->capacity;

    if (new_capacity == 0) {
        if (self->items != NULL) {
            debug("%s: disposing %u items", debug_name_get(self), self->capacity);
            mem.free(self->items);
            self->items = NULL;
            self->capacity = 0;
            return CODE_SUCCESS;
        } else {
            self->capacity = 0;
            return error(CODE_ALLOC_FAIL, "%s: already empty", debug_name_get(self), new_capacity);
            return CODE_NO_DATA;
        }
    } else if (new_capacity > prev_capacity) {
        mlen_t max = MAX_TYPE_VALUE(self->item_size);
        new_capacity = minu32(new_capacity, max);

        debug("%s: expanding to capacity %u (%u bytes)", debug_name_get(self), new_capacity, self->item_size * new_capacity);
        void *new_items;
        if (self->items == NULL) {
            new_items = self->mem->alloc(self->item_size * new_capacity);
        } else {
            new_items = self->mem->realloc(self->items, self->item_size * new_capacity);
        }
        
        if (new_items != NULL) {
            self->items = new_items;
            self->capacity = new_capacity;
            for (container_size_tr i = prev_capacity; i < new_capacity; i++) {
                container_item_init(&self->items[i], self, NULL);
            }
            return CODE_SUCCESS;
        } else {
            return error(CODE_ALLOC_FAIL, "%s: failed to expand to capacity %u", debug_name_get(self), new_capacity);
        }
    } else if (new_capacity < prev_capacity) {
        // trim the end?
        debug("%s: shrinking capacity to %u (%u bytes)", debug_name_get(self), new_capacity, self->item_size * new_capacity);
        void *new_items = self->mem->realloc(self->items, self->item_size * new_capacity);

        if (new_items != NULL) {
            // TODO: is this necessary? realloc should already have shrunk the array in place?
            // mem.cpy(new_items, self->items, new_capacity * self->item_size);
            // mem.free(self->items);
            self->items = new_items;
            self->capacity = new_capacity;

            return CODE_SUCCESS;
        } else {
            return error(CODE_ALLOC_FAIL, "%s: failed to shrink capacity to %u", debug_name_get(self), new_capacity);
        }
    } else {
        return error(CODE_UNHANDLED, "%s: invalid resize from %u to %u", debug_name_get(self), self->capacity, new_capacity);
    }
}

void container_dispose(container_t *self) {
    if (self->items != NULL) {
        // for (container_size_tr i = 0; i < self->capacity; i++) {
        //     container_item_reset(self->items + (i * self->item_size));
        // }
        self->mem->free(self->items);
        self->items = NULL;
    }
    self->capacity = 0;
}





//******** ITERATORS/ENUMERATORS ********//

static ptr_t __iterator_end_token;

bool iterator_next(iterator_t *self) {
    if (self->current == __iterator_end_token) {
        return false;
    }

    self->current = self->next(self);

    return self->current != __iterator_end_token;
}

void *iterator_end(iterator_t *self) {
    self->current = __iterator_end_token;
    return __iterator_end_token;
}