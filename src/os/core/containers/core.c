#include "t3/containers/core.h"
#include "t3/math.h"
#include "t3/core/log.h"


#if OS_CAPS(CORE_CONTAINERS)

#define __CONTAINER_LOG_REVERT CONTAINER_LOG
#undef CONTAINER_LOG
#define CONTAINER_LOG self->log

IDGEN_CREATE(container);


static char *__container_types[] = {
    "container",
    "array",
    "arraylist",
    "linklist",
    "sortlist",
    "stack",
    "queue",
    "pool",
    "hashtable",
    "custom"
};


static int container_init_values(container_t *self, container_item_init_t *item_init);
static int container_prealloc_values(container_t *self, bool overwrite_existing);
static int container_preset_values(container_t *self, void **values, container_size_t value_count, bool overwrite_existing);

static code_t __null_get_iterator(container_t *self, iterator_t *itr, iterator_target_t target, iterator_dir_t dir) {
    return error(CODE_UNSUPPORTED, "container.get_iterator: not implemented for container type %s", 
        __container_types[self->container_type]);
}

static code_t __null_remove_item(container_t *self, void *item) {
    return error(CODE_UNSUPPORTED, "container.remove_item: not implemented for container type %s", 
        __container_types[self->container_type]);
}

code_t container_init(container_t *self, container_config_t *config) {
    if (config == NULL) {
        config = &CONTAINER_CONFIG();
    }
    
    self->id = idgen_next(&__container_ids);
    self->impl = config->impl;
    self->mem = config->mem != NULL ? config->mem : ALLOCATOR_DEFAULT;

    // TODO: allow custom container type id's? right now we only infer the debug_name from it...
    // if (config->container_type > CONTAINER_TYPE_CUSTOM) {
    //     config->container_type = CONTAINER_TYPE_CUSTOM;
    // }

    char *container_type_str = __container_types[config->container_type >= 
            CONTAINER_TYPE_CUSTOM ? CONTAINER_TYPE_CUSTOM : config->container_type];

    if (strnlen(config->debug_name, sizeof(config->debug_name)) > 0) {
        debug_name_set(self, config->debug_name);
    } else {
        // generate a name based on the container type and id
        void *name_end = MEMCCPY_FROM(self->mem, self->debug_name, container_type_str, 0, sizeof(self->debug_name));
        itoa(self->id, name_end - 1, 10);
    }
    self->item_size = config->item_size;
    self->item_type = config->item_type;
    self->container_type = config->container_type;
    self->capacity = 0;
    self->max_capacity = config->max_capacity;
    self->flags = 0;
    self->items = NULL;
    idgen_init(&self->idgen, 1);
    set_flags(self->flags, CONTAINER_FLAG_AUTO_EXPAND, config->auto_expand);
    self->container_item_init = config->container_item_init;
    self->get_iterator = config->get_iterator ? config->get_iterator : __null_get_iterator;
    self->remove_item = config->remove_item ? config->remove_item : __null_remove_item;

#if OS_CAPS(CORE_LOG)
    self->log = config->log;

    if (config->log_config != NULL) {
        // TODO: use container type name for tag?
        config->log_config->tag = container_type_str;

        if (self->log != NULL) {
            component_log_init(self->log, self, self->debug_name, config->log_config);
        } else {
            self->log = component_log_create(self, self->debug_name, config->log_config);
        }
    }
#endif

    if (config->init_capacity > 0) {
        try_fail(container_resize(self, config->init_capacity));

        if (config->item_init.values != NULL || config->item_init.prealloc) {
            int count = container_init_values(self, &config->item_init);
            if (count < config->init_capacity) {
                return container_error(CODE_INIT_FAIL, "failed to fully init container values, init %u/%u", 
                    count, config->init_capacity);
            } else if (count < self->capacity) {
                container_warn("failed to init all values, only %i/%i", count, self->capacity);
                return CODE_PARTIAL_SUCCESS;
            }
        }
    } else if (config->item_init.values != NULL || config->item_init.prealloc) {
        // TODO: should this just be an error? allow 0 length arrays?
        container_warn("array_init: init_capacity must be > 0 when item_init.values or prealloc is provided");
        // result = error(CODE_INVALID_ARGS, "array_init: capacity must be > 0 when item_init.values or prealloc is provided");
    }

    return CODE_SUCCESS;
}

bool container_is_initialized(container_t *self) {
    // TODO: better check here? maybe an explicit flag?
    return self->item_size > 0;
}

container_item_t *container_get_item(container_t *self, container_index_t index) {
    if (index >= 0 && index < self->capacity) {
        return (container_item_t *)(((ptr_t)self->items) + (self->item_size * index));
    } else if (index < 0 && -index <= self->capacity) {
        // allow grabbing items from the end of the array using negative indexes
        return (container_item_t *)(((ptr_t)self->items) + (self->item_size * (self->capacity + index)));
    } else {
        return NULL;
    }
}

void container_item_reset(container_item_t *item) {
    item->value = NULL;
    item->flags = 0;
}

static code_t __container_item_init(container_item_t *item, void *container, void *value) {
    container_item_reset(item);
    item->container = container;
    item->value = value;
    item->id = idgen_next(&item->container->idgen);
    return CODE_SUCCESS;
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
        return container_error(CODE_NO_DATA, "cannot preallocate empty container");
    } 

    mlen_t item_size = self->item_type.size_hint;

    if (datatype_is_valid(self->item_type.datatype)) {
        item_size = datatype_get_size(self->item_type.datatype, self->item_type.size_hint, NULL);
    }

    if (item_size > 0) {
        if (overwrite_existing) {
            void *init_values = MALLOC0_FROM(self->mem, item_size * self->capacity);
            if (init_values != NULL) {
                for (len_t i = 0; i < self->capacity; i++) {
                    container_item_t *item = container_get_item(self, i);
                    item->value = init_values + (i * item_size);
                    set_flags(item->flags, CONTAINER_ITEM_FLAG_PREALLOCD, true);
                }
                container_debug("array_init: prealloc %i items of size %i", self->capacity, item_size);
                return self->capacity;
            } else {
                return container_error(CODE_ALLOC_FAIL, "failed to allocate array items");
            }
        } else {
            // find all empty items and preallocate them
            container_size_t count = 0;
            for (len_t i = 0; i < self->capacity; i++) {
                if (container_get_item(self, i)->value == NULL) {
                    count++;
                }
            }

            if (count > 0) {
                void *init_values = MALLOC0_FROM(self->mem, item_size * count);
                container_size_t allocd = 0;
                for (len_t i = 0; i < self->capacity; i++) {
                    if (allocd >= count) {
                        // TODO: warn here? shouldn't normally reach here?
                        break;
                    }
                    container_item_t *item = container_get_item(self, i);
                    if (item->value == NULL) {
                        item->value = init_values + (count * item_size);
                        set_flags(item->flags, CONTAINER_ITEM_FLAG_PREALLOCD, true);
                        allocd++;
                    }
                }
                container_debug("array_init: prealloc %i items of size %i", 
                    self->capacity, item_size);
                return allocd;
            } else {
                return container_error(CODE_INVALID_SELECTION, "no empty items to preallocate");
            }
        }
    } else {
        return container_error(CODE_INVALID_ARGS, "prealloc specified with invalid datatype/size_hint: %i/%i", 
            self->item_type.datatype, self->item_type.size_hint);
    }
}

static int container_preset_values(container_t *self, void **values, container_size_t value_count, bool overwrite_existing) {
    int count = 0;
    for (len_t i = 0; i < self->capacity; i++) {
        if (i < value_count) {
            container_item_t *item = container_get_item(self, i);
            if (overwrite_existing || item->value == NULL) {
                item->value = values[i];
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
    if (new_capacity == self->capacity) {
        return CODE_NO_CHANGE;
    }
    if (self->max_capacity > 0 && new_capacity > self->max_capacity) {
        if (self->capacity < self->max_capacity) {
            new_capacity = self->max_capacity;
            container_warn("container_resize: new capacity %u exceeds max capacity %u, resizing to max capacity", 
                new_capacity, self->max_capacity);
        } else {
            return container_error(CODE_INVALID_ARGS, "container_resize: container is already at max capacity %u", 
                new_capacity, self->max_capacity);
        }
    }

    container_size_tr prev_capacity = self->capacity;

    if (new_capacity == 0) {
        if (self->items != NULL) {
            container_debug("disposing %u items", self->capacity);
            FREE_FROM(self->mem, self->items);
            self->items = NULL;
            self->capacity = 0;
            return CODE_SUCCESS;
        } else {
            self->capacity = 0;
            return container_error(CODE_ALLOC_FAIL, "already empty", new_capacity);
            return CODE_NO_DATA;
        }
    } else if (new_capacity > prev_capacity) {
        mlen_t max = MAX_TYPE_VALUE(self->item_size);
        new_capacity = minu32(new_capacity, max);

        container_debug("expanding to capacity %u (%u bytes)", new_capacity, self->item_size * new_capacity);
        void *new_items = NULL;

        // HACK: due to the fact that an alloc call could lead to another call to this container
        // before this function gets a chance to indicate it's new capacity, leading to an 
        // auto-expand call because capacity is still 0, so we don't know if we're already in the 
        // middle of expanding. so, setting this ahead of the alloc bypasses that issue.
        container_size_t prev_capacity = self->capacity;
        self->capacity = new_capacity;
        
        if (self->items == NULL) {
            new_items = MALLOC0_FROM(self->mem, self->item_size * new_capacity);
        } else {
            if (self->mem->realloc0 != NULL) {
                new_items = REALLOC0_FROM(self->mem, self->items, self->item_size * new_capacity);
            } else {
                new_items = REALLOC_FROM(self->mem, self->items, self->item_size * new_capacity);
                if (new_items != NULL) {
                    // manually zero-out the new items
                    MEMSET_FROM(self->mem, new_items + (self->item_size * prev_capacity), 0, self->item_size * (new_capacity - prev_capacity));
                    // self->mem->set(new_items + (self->item_size * prev_capacity), 0, self->item_size * (new_capacity - prev_capacity));
                }
            }
        }
        
        if (new_items != NULL) {
            self->items = new_items;
            for (container_size_tr i = prev_capacity; i < new_capacity; i++) {
                container_item_t *item = container_get_item(self, i);
                __container_item_init(item, self, NULL);
                // use the custom item init function if provided
                if (self->container_item_init != NULL) {
                    self->container_item_init(self, item, NULL);
                }
            }
            if (has_flags(self->flags, CONTAINER_FLAG_PREALLOC)) {
                container_prealloc_values(self, false);
            }
            return CODE_SUCCESS;
        } else {
            // revert capactity to previous value, due to the HACK described above ^^
            self->capacity = prev_capacity;
            return container_error(CODE_ALLOC_FAIL, "failed to expand to capacity %u", new_capacity);
        }
    } else if (new_capacity < prev_capacity) {
        // trim the end?
        container_debug("shrinking capacity to %u (%u bytes)", new_capacity, self->item_size * new_capacity);

        // free any preallocated item values
        for (int i = 0; i < self->capacity; i++) {
            container_item_t *item = container_get_item(self, i);
            if (item->value != NULL && has_flags(item->flags, CONTAINER_ITEM_FLAG_PREALLOCD)) {
                TRY_FREE_FROM(self->mem, item->value);
            }
            item->value = NULL;
        }
        
        void *new_items = REALLOC_FROM(self->mem, self->items, self->item_size * new_capacity);

        if (new_items != NULL) {
            // TODO: is this necessary? realloc should already have shrunk the array in place?
            // self->mem->cpy(new_items, self->items, new_capacity * self->item_size);
            // self->mem->free(self->items);
            self->items = new_items;
            self->capacity = new_capacity;

            return CODE_SUCCESS;
        } else {
            return container_error(CODE_ALLOC_FAIL, "failed to shrink capacity to %u", new_capacity);
        }
    } else {
        return container_error(CODE_UNHANDLED, "invalid resize from %u to %u", self->capacity, new_capacity);
    }
}

void container_dispose(container_t *self) {
    if (self->items != NULL) {
        for (container_size_tr i = 0; i < self->capacity; i++) {
            container_item_t *item = container_get_item(self, i);
            if (item->value != NULL && has_flags(item->flags, CONTAINER_ITEM_FLAG_PREALLOCD)) {
                TRY_FREE_FROM(self->mem, item->value);
            }
            item->value = NULL;
        }
        FREE_FROM(self->mem, self->items);
        self->items = NULL;
    }
    self->capacity = 0;
}

void *container_find_first(container_t *self, iterator_target_t target, linq_predicate_t predicate, void *args) {
    if (self->get_iterator != NULL) {
        iterator_t itr;
        self->get_iterator(self, &itr, target, ITERATOR_DIR_FORWARD);
        while (iterator_next(&itr)) {
            if (predicate(itr.current, args)) {
                iterator_end(&itr);
                return itr.current;
            }
        }
    }
    return NULL;
}

void *container_find_first_item(container_t *self, void *item) {
    datatype_comparison_t comparison = {
        .datatype = self->item_type.datatype,
        .a = item,
        .b = NULL
    };
    return container_find_first(self, ITERATOR_TARGET_ITEM_VALUE, datatype_compare_predicate, &comparison);
    
    // if (self->get_iterator != NULL) {
    //     iterator_t itr;
    //     self->get_iterator(self, &itr, ITERATOR_DIR_FORWARD);
    //     while (iterator_next(&itr)) {

    //         if (datatype_compare(self->item_type.datatype, item, itr.current) == 0) {
    //             iterator_end(&itr);
    //             return itr.current;
    //         }
    //     }
    // }
    // return NULL;
}

void *container_find_last(container_t *self, iterator_target_t target, linq_predicate_t predicate, void *args) {
    if (self->get_iterator != NULL) {
        iterator_t itr;
        self->get_iterator(self, &itr, target, ITERATOR_DIR_REVERSE);
        while (iterator_next(&itr)) {
            if (predicate(itr.current, args)) {
                iterator_end(&itr);
                return itr.current;
            }
        }
    } else {
        error(CODE_UNIMPLEMENTED, "container of type %i does not implement get_iterator", self->container_type);
    }
    return NULL;
}

void *container_find_last_item(container_t *self, void *item) {
    datatype_comparison_t comparison = {
        .datatype = self->item_type.datatype,
        .a = item,
        .b = NULL
    };
    return container_find_last(self, ITERATOR_TARGET_ITEM_VALUE, datatype_compare_predicate, &comparison);

    // if (self->get_iterator != NULL) {
    //     iterator_t itr;
    //     self->get_iterator(self, &itr, ITERATOR_DIR_REVERSE);
    //     while (iterator_next(&itr)) {
    //         if (datatype_compare(self->item_type.datatype, item, itr.current) == 0) {
    //             iterator_end(&itr);
    //             return itr.current;
    //         }
    //     }
    // } else {
    //     error(CODE_UNIMPLEMENTED, "container of type %i does not implement get_iterator", self->container_type);
    // }
    // return NULL;
}

len_t container_remove_all(container_t *self, iterator_target_t target, linq_predicate_t predicate, void *args) {
    if (self->remove_item == NULL) {
        return error(CODE_UNIMPLEMENTED, "container of type %i does not implement remove_item", self->container_type);
    }
    if (self->get_iterator == NULL) {
        return error(CODE_UNIMPLEMENTED, "container of type %i does not implement get_iterator", self->container_type);
    }

    len_t removed = 0;
    iterator_t itr;
    self->get_iterator(self, &itr, target, ITERATOR_DIR_REVERSE);

    while (iterator_next(&itr)) {
        if (predicate(itr.current, args)) {
            if_try(self->remove_item(self, itr.current)) {
                removed++;
            }
        }
    }

    return removed;
}

code_t container_get_iterator(container_t *self, iterator_t *itr, iterator_target_t target, iterator_dir_t dir) {
    if (self->get_iterator != NULL) {
        return self->get_iterator(self, itr, target, dir);
    } else {
        return error(CODE_UNIMPLEMENTED, "container of type %i does not implement get_iterator", self->container_type);
    }
}

code_t container_remove_item(container_t *self, iterator_target_t target, void *item) {
    if (self->remove_item != NULL) {
        return self->remove_item(self, item);
    } else {
        return error(CODE_UNIMPLEMENTED, "container of type %i does not implement remove_item", self->container_type);
    }
}




//******** ITERATORS/ENUMERATORS ********//

static ptr_t __iterator_end_token = (ptr_t)0xFFFFFFFF;

void iterator_init(iterator_t *self, void *container_impl, iterate_func_t next, iterator_target_t target, iterator_dir_t dir) {
    self->container = container_impl;
    self->dir = dir;
    self->target = target;
    self->current = NULL;
    // self->state = __iterator_end_token;
    self->state = NULL;
    self->next = next;
}

len_t iterator_count(iterator_t *self) {
    if (self->container == NULL) {
        return error(CODE_NULL_REF, "iterator_count: container is NULL");
    }

    len_t count = 0;
    iterator_t counter;
    // start a new iterator to count items from the beginning
    container_get_iterator(self->container, &counter, self->target, self->dir);
    if (counter.next == NULL) {
        return error(CODE_NULL_REF, "iterator_count: next function is null, cannot count");
    }

    while (iterator_next(&counter)) {
        count++;
    }

    return count;
}

len_t iterator_remaining(iterator_t *self) {
    if (self->container == NULL) {
        return error(CODE_NULL_REF, "iterator_count: container is NULL");
    }

    iterator_t __bak = *self; // backup current iterator state
    len_t count = 0;

    // use the current iterator to count remaining items
    while (iterator_next(self)) {
        count++;
    }
    *self = __bak; // restore iterator state

    return count;
}

bool iterator_next(iterator_t *self) {
    if (self->current == __iterator_end_token) {
        return false;
    }

    if (self->next != NULL) {
        self->current = self->next(self);
    } else {
        error(CODE_NULL_REF, "iterator_next: next function is null, cannot iterate");
        self->current = __iterator_end_token;
    }

    return self->current != __iterator_end_token;
}

void *iterator_end(iterator_t *self) {
    self->current = __iterator_end_token;
    return __iterator_end_token;
}

static void *iterator_simple_next(iterator_t *self) {
    iterator_simple_t *simple = (iterator_simple_t *)self;
    mindex_t i = (mindex_t)self->state;

    if (simple->item_count == 0) {
        return __iterator_end_token;
    }

    if (self->dir == ITERATOR_DIR_FORWARD) {
        if (i >= (mindex_t)simple->item_count) {
            return __iterator_end_token;
        } else {
            // simple->base.container += simple->item_size;
            simple->item_count--;
            i++;
        }
    } else {
        if (i < 0) {
            return __iterator_end_token;
        } else {
            // simple->base.container -= simple->item_size;
            simple->item_count++;
            i--;
        }
    }

    self->state = (void *)i;

    return (void *)simple->base.container + (i * simple->item_size);
}

void iterator_simple_init(iterator_simple_t *self, void *items, size_t item_size, len_t item_count, iterator_dir_t dir, iterate_func_t next) {
    if (next == NULL) {
        next = iterator_simple_next;
    }

    iterator_init(&self->base, items, next, ITERATOR_TARGET_CONTAINER_ITEM, dir);
    self->item_count = item_count;
    self->item_size = item_size;

    if (dir == ITERATOR_DIR_FORWARD) {
        self->base.state = (void *)(mindex_t)-1;
    } else {
        self->base.state = (void *)((mindex_t)(item_count));
    }
}




#undef CONTAINER_LOG
#define CONTAINER_LOG __CONTAINER_LOG_REVERT
#undef __CONTAINER_LOG_REVERT

#endif


