#include "t3/containers/core.h"
#include "t3/math.h"
#include "t3/core/log.h"


#define __CONTAINER_LOG_REVERT CONTAINER_LOG
#undef CONTAINER_LOG
#define CONTAINER_LOG self->log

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


static int container_init_values(container_t *self, container_item_init_t *item_init);
static int container_prealloc_values(container_t *self, bool overwrite_existing);
static int container_preset_values(container_t *self, void **values, container_size_t value_count, bool overwrite_existing);


int container_init(container_t *self, container_create_args_t *args) {
    self->id = idgen_next(&__container_ids);

    // TODO: allow custom container type id's? right now we only infer the debug_name from it...
    // if (args->container_type > CONTAINER_TYPE_CUSTOM) {
    //     args->container_type = CONTAINER_TYPE_CUSTOM;
    // }
    
    if (strnlen(args->debug_name, sizeof(args->debug_name)) > 0) {
        debug_name_set(self, args->debug_name);
    } else {
        // generate a name based on the container type and id
        void *name_end = memccpy(self->debug_name, __container_types[args->container_type >= 
            CONTAINER_TYPE_CUSTOM ? CONTAINER_TYPE_CUSTOM : args->container_type], 0, sizeof(self->debug_name));
        itoa(self->id, name_end - 1, 10);
    }
    self->item_size = args->item_size;
    self->item_type = args->item_type;
    self->capacity = 0;
    self->flags = 0;
    self->items = NULL;
    idgen_init(&self->idgen, 1);
    self->mem = args->mem == NULL ? mem : args->mem;
    set_flags(self->flags, CONTAINER_FLAG_AUTO_EXPAND, args->auto_expand);
    

    if (args->log_config != NULL) {
        // TODO: use container type name for tag?
        args->log_config->tag = "container";
        self->log = component_log_create(self, self->debug_name, args->log_config);
    } else {
        self->log = NULL;
    }

    if (args->init_capacity > 0) {
        try_fail(container_resize(self, args->init_capacity));

        if (args->item_init.values != NULL || args->item_init.prealloc) {
            int count = container_init_values(self, &args->item_init);
            if (count < args->init_capacity) {
                return container_error(CODE_INIT_FAIL, "%s: failed to fully init container values, init %u/%u", 
                    debug_name_get(self), count, args->init_capacity);
            } else if (count < self->capacity) {
                container_warn("%s: failed to init all values, only %i/%i", debug_name_get(self), count, self->capacity);
            }
            return count;
        }
    } else if (args->item_init.values != NULL || args->item_init.prealloc) {
        // TODO: should this just be an error? allow 0 length arrays?
        container_warn("%s: array_init: init_capacity must be > 0 when item_init.values or prealloc is provided", debug_name_get(self));
        // result = error(CODE_INVALID_ARGS, "array_init: capacity must be > 0 when item_init.values or prealloc is provided");
    }

    return CODE_SUCCESS;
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

static int container_init_values(container_t *self, container_item_init_t *item_init) {
    // since item_init is a union, values will appear not-null even if prealloc is set
    // and prealloc will appear true even if values is set
    // so we need to distinguish them here by checking that the values pointer is not null
    // and points to an address higher than "true" (which is 1)
    if (item_init->values != NULL && (size_t)item_init->values > item_init->prealloc) {
        return container_preset_values(self, item_init->values, self->capacity, true);
    } else if (item_init->prealloc) {
        set_flags(self->flags, CONTAINER_FLAG_PREALLOC, true);
        return container_prealloc_values(self, true);
    } else {
        return 0;
    }
}

static int container_prealloc_values(container_t *self, bool overwrite_existing) {
    if (self->capacity == 0) {
        return container_error(CODE_NO_DATA, "%s: cannot preallocate empty container", debug_name_get(self));
    } 

    mlen_t item_size = self->item_type.size_hint;

    if (datatype_is_valid(self->item_type.datatype)) {
        item_size = datatype_get_size(self->item_type.datatype, self->item_type.size_hint, NULL);
    }

    if (item_size > 0) {
        if (overwrite_existing) {
            void *init_values = self->mem->alloc0(item_size * self->capacity);
            if (init_values != NULL) {
                for (len_t i = 0; i < self->capacity; i++) {
                    self->items[i].value = init_values + (i * item_size);
                    set_flags(self->items[i].flags, CONTAINER_ITEM_FLAG_PREALLOCD, true);
                }
                container_debug("array_init: prealloc %i items of size %i", self->capacity, item_size);
                return self->capacity;
            } else {
                return container_error(CODE_ALLOC_FAIL, "%s: failed to allocate array items", 
                    debug_name_get(self));
            }
        } else {
            // find all empty items and preallocate them
            container_size_t count = 0;
            for (len_t i = 0; i < self->capacity; i++) {
                if (self->items[i].value == NULL) {
                    count++;
                }
            }

            if (count > 0) {
                void *init_values = mem->alloc0(item_size * count);
                container_size_t allocd = 0;
                for (len_t i = 0; i < self->capacity; i++) {
                    if (allocd >= count) {
                        // TODO: warn here? shouldn't normally reach here?
                        break;
                    }
                    if (self->items[i].value == NULL) {
                        self->items[i].value = init_values + (count * item_size);
                        set_flags(self->items[i].flags, CONTAINER_ITEM_FLAG_PREALLOCD, true);
                        allocd++;
                    }
                }
                container_debug("%s: array_init: prealloc %i items of size %i", 
                    debug_name_get(self), self->capacity, item_size);
                return allocd;
            } else {
                return container_error(CODE_INVALID_SELECTION, "%s: no empty items to preallocate", 
                    debug_name_get(self));
            }
        }
    } else {
        return container_error(CODE_INVALID_ARGS, "%s: prealloc specified with invalid datatype/size_hint: %i/%i", 
            debug_name_get(self), self->item_type.datatype, self->item_type.size_hint);
    }
}

static int container_preset_values(container_t *self, void **values, container_size_t value_count, bool overwrite_existing) {
    int count = 0;
    for (len_t i = 0; i < self->capacity; i++) {
        if (i < value_count) {
            if (overwrite_existing || self->items[i].value == NULL) {
                self->items[i].value = values[i];
                count++;
            }
        } else {
            break;
        }
    }
    return count;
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
            container_debug("%s: disposing %u items", debug_name_get(self), self->capacity);
            mem->free(self->items);
            self->items = NULL;
            self->capacity = 0;
            return CODE_SUCCESS;
        } else {
            self->capacity = 0;
            return container_error(CODE_ALLOC_FAIL, "%s: already empty", debug_name_get(self), new_capacity);
            return CODE_NO_DATA;
        }
    } else if (new_capacity > prev_capacity) {
        mlen_t max = MAX_TYPE_VALUE(self->item_size);
        new_capacity = minu32(new_capacity, max);

        container_debug("%s: expanding to capacity %u (%u bytes)", debug_name_get(self), new_capacity, self->item_size * new_capacity);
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
            if (has_flags(self->flags, CONTAINER_FLAG_PREALLOC)) {
                container_prealloc_values(self, false);
            }
            return CODE_SUCCESS;
        } else {
            return container_error(CODE_ALLOC_FAIL, "%s: failed to expand to capacity %u", debug_name_get(self), new_capacity);
        }
    } else if (new_capacity < prev_capacity) {
        // trim the end?
        container_debug("%s: shrinking capacity to %u (%u bytes)", debug_name_get(self), new_capacity, self->item_size * new_capacity);

        // free any preallocated item values
        for (int i = 0; i < self->capacity; i++) {
            if (self->items[i].value != NULL && has_flags(self->items[i].flags, CONTAINER_ITEM_FLAG_PREALLOCD)) {
                self->mem->try_free(self->items[i].value);
            }
            self->items[i].value = NULL;
        }
        
        void *new_items = self->mem->realloc(self->items, self->item_size * new_capacity);

        if (new_items != NULL) {
            // TODO: is this necessary? realloc should already have shrunk the array in place?
            // mem->cpy(new_items, self->items, new_capacity * self->item_size);
            // mem->free(self->items);
            self->items = new_items;
            self->capacity = new_capacity;

            return CODE_SUCCESS;
        } else {
            return container_error(CODE_ALLOC_FAIL, "%s: failed to shrink capacity to %u", debug_name_get(self), new_capacity);
        }
    } else {
        return container_error(CODE_UNHANDLED, "%s: invalid resize from %u to %u", debug_name_get(self), self->capacity, new_capacity);
    }
}

void container_dispose(container_t *self) {
    if (self->items != NULL) {
        for (container_size_tr i = 0; i < self->capacity; i++) {
            if (self->items[i].value != NULL && has_flags(self->items[i].flags, CONTAINER_ITEM_FLAG_PREALLOCD)) {
                self->mem->try_free(self->items[i].value);
            }
            self->items[i].value = NULL;
        }
        self->mem->free(self->items);
        self->items = NULL;
    }
    self->capacity = 0;
}





//******** ITERATORS/ENUMERATORS ********//

static ptr_t __iterator_end_token;

void iterator_init(iterator_t *self, void *container, iterate_func_t next) {
    self->container = container;
    self->current = NULL;
    self->state = __iterator_end_token;
    self->next = next;
}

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


#undef CONTAINER_LOG
#define CONTAINER_LOG __CONTAINER_LOG_REVERT
#undef __CONTAINER_LOG_REVERT
