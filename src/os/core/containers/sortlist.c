#include "t3/containers/sortlist.h"
#include "t3/core/mem.h"


#define SORTLIST_MIN_CAPACITY 4

#define __CONTAINER_LOG_REVERT CONTAINER_LOG
#undef CONTAINER_LOG
#define CONTAINER_LOG self->base.base.log


static code_t __validate_base_list(sortlist_t *self) {
    if (self->count != self->base.count) {
        // TODO: determine which count is correct...
        self->count = self->base.count;
        return error(CODE_INVALID_STATE, "sortlist_validate: count mismatch");
    }

    return CODE_SUCCESS;
}

static code_t __change_list_count(sortlist_t *self, int change) {
    if (change < 0 && self->count < abs(change)) {
        container_error(CODE_INVALID_STATE, "changing self count by %d would result in negative count", 
            change);
        self->count = 0;
    } else {
#if LINKLIST_LOG_COUNT
        container_debug("changing self count by %d from %i to %i", 
            change, self->count, (self->count + change));
#endif
        self->count += change;
    }
    return __validate_base_list(self);
}

code_t sortlist_init(sortlist_t *self, sortlist_config_t *config) {
    if (config == NULL) {
        config = &SORTLIST_CONFIG();
    }

    linklist_config_t base_args = LINKLIST_CONFIG();
    base_args.mem = config->mem;
#ifdef DEBUG
    MEMCCPY_FROM(config->mem, base_args.debug_name, config->debug_name, 0, sizeof(debug_name_t));
#endif
    base_args.auto_expand = config->auto_expand;
    base_args.init_capacity = config->init_capacity > SORTLIST_MIN_CAPACITY ? config->init_capacity : SORTLIST_MIN_CAPACITY;
    base_args.type = LINKLIST_TYPE_SORTLIST;
    base_args.impl = self;
#if OS_CAPS(CORE_LOG)
    base_args.log = config->log;
    base_args.log_config = config->log_config;
#endif

    try_fail(linklist_init(&self->base, &base_args));

    self->item_type = config->item_type;
    self->allow_duplicates = config->allow_duplicates;
    self->compare = config->compare;
    self->sort_dir = config->sort_dir;
    self->count = 0;
    self->auto_sort = config->auto_sort;
    self->is_sorted = false;

    return CODE_SUCCESS;
}

code_t sortlist_sort(sortlist_t *self) {
    if (self->compare == NULL) {
        return error(CODE_UNIMPLEMENTED, "sortlist_sort: compare function is null");
    }

    if (self->is_sorted) {
        warn("sortlist_sort: sortlist is already sorted, operation may be redundant");
    }

    uint32_t iitem = 0;
    linked_item_t *item = self->base.head;
    while (item != NULL) {
        if (!PTR_VALID_RAM(item)) {
            return error(CODE_INVALID_STATE, "sortlist_sort: item %p is not a valid pointer", item);
        }

        if (item->base.value == NULL) {
            // skip null values
            warn("sortlist_sort: skipping NULL item value in sortlist");
        } else {
            linked_item_t *next_item = item->next;
            linked_item_t *prev_item = NULL;
            uint32_t inext = 0;
            while (next_item != NULL) {
                if (!PTR_VALID_RAM(next_item)) {
                    return error(CODE_INVALID_STATE, "sortlist_sort: next_item %p is not a valid pointer", next_item);
                }

                prev_item = next_item;
                
                
                if (next_item->base.value == NULL) {
                    // skip null values
                    warn("sortlist_sort: skipping NULL next_item value in sortlist");
                } else {
                    datatype_comparison_t comparison = {
                        .a = item->base.value,
                        .b = next_item->base.value,
                        .datatype = self->item_type.datatype
                    };
                    if ((self->sort_dir == SORT_DIR_ASCENDING && self->compare(&comparison) > 0) ||
                        (self->sort_dir == SORT_DIR_DESCENDING && self->compare(&comparison) < 0)) {
                        // sort dir is ascending and item is greater than next_item, so we need to swap them
                        // try_fail(linklist_move_item_after(&self->base, item, next_item));
                        void *temp = item->base.value;
                        item->base.value = next_item->base.value;
                        next_item->base.value = temp;
                    }
                    // else if (self->sort_dir == SORT_DIR_DESCENDING && self->compare(&comparison) < 0) {
                    //     // sort dir is descending and item is less than next_item, so we need to swap them
                    //     // try_fail(linklist_move_item_after(&self->base, item, next_item));
                    //     void *temp = item->base.value;
                    //     item->base.value = next_item->base.value;
                    //     next_item->base.value = temp;
                    // }
                }

                if (next_item->next != NULL && !PTR_VALID_RAM(next_item->next)) {
                    return error(CODE_INVALID_STATE, "sortlist_sort: next_item->next %p is not a valid pointer", next_item->next);
                }

                linked_item_t *temp = next_item;
                next_item = next_item->next;
                prev_item = next_item;
                inext++;
            }
        }

        if (item->next != NULL && !PTR_VALID_RAM(item->next)) {
            return error(CODE_INVALID_STATE, "sortlist_sort: item->next %p is not a valid pointer", item->next);
        }

        item = item->next;
        iitem++;
    }

    self->is_sorted = true;
    return CODE_SUCCESS;
}

code_t sortlist_get_at(sortlist_t *self, index_t index, void **value) {
    if (index >= self->count) {
        return error(CODE_OUT_OF_BOUNDS, "sortlist_get_at: index out of bounds");
    }

    linked_item_t *item = self->base.head;
    for (index_t i = 0; i < index; i++) {
        item = item->next;
    }

    *value = item->base.value;
    return CODE_SUCCESS;
}

code_t sortlist_add(sortlist_t *self, void *value) {
    if (value == NULL) {
        warn("sortlist_add: adding NULL value to sortlist");
    }

    if (self->count == 0 || !self->auto_sort) {
        self->is_sorted = false;
        try_fail(linklist_push(&self->base, value, 0));
        return __change_list_count(self, 1);
    } else if (self->compare == NULL) {
        warn("sortlist_add: compare function is null, item will be appended");
        self->is_sorted = false;
        try_fail(linklist_push(&self->base, value, 0));
        try_fail(__change_list_count(self, 1));
        return CODE_PARTIAL_SUCCESS;
    }

    // if we reach here, auto_sort is enabled and compare function is set
    // if we're not sorted at this point, we need to sort first so we can insert the item in the correct position
    if (!self->is_sorted) {
        sortlist_sort(self);
    }

    linked_item_t *item = self->base.head;
    datatype_comparison_t comparison = {
        .a = value,
        .b = NULL,
        .datatype = self->base.base.item_type.datatype
    };

    // a duplicate is the same value twice. two items that compare as equal (two procs of
    // the same priority) are not duplicates: this used to reject the second one.
    if (!self->allow_duplicates) {
        for (linked_item_t *existing = self->base.head; existing != NULL; existing = existing->next) {
            if (existing->base.value == value) {
                return error(CODE_VALUE_EXISTS, "item already exists in sortlist and allow_duplicates is false");
            }
        }
    }
    
    // before the first item that sorts after it, so items that compare as equal keep the
    // order they were added in
    while (item != NULL) {
        comparison.b = item->base.value;
        if (self->compare(&comparison) < 0) {
            linked_item_t *new_item = linklist_insert_before_item(&self->base, item, value);
            if (new_item == NULL) {
                return CODE_ALLOC_FAIL;
            }
            break;
        }

        if (item->next == NULL || item == self->base.tail) {
            // reached the end of the list, add to the end
            linked_item_t *new_item = linklist_insert_after_item(&self->base, item, value);
            if (new_item == NULL) {
                return CODE_ALLOC_FAIL;
            }
            break;
        }
        
        item = item->next;
    }

    return __change_list_count(self, 1);
}

void *sortlist_dequeue(sortlist_t *self) {
    void *item = linklist_dequeue(&self->base, NULL);

    if (item != NULL) {
        try(__change_list_count(self, -1));
    }

    return item;
}

void *sortlist_pop(sortlist_t *self) {
    void *item = linklist_pop(&self->base, NULL);

    if (item != NULL) {
        try(__change_list_count(self, -1));
    }

    return item;
}

void *sortlist_peek_head(sortlist_t *self) {
    return linklist_peek_head(&self->base);
}

void *sortlist_peek_tail(sortlist_t *self) {
    return linklist_peek_tail(&self->base);
}

code_t sortlist_remove(sortlist_t *self, void *value) {
    // remove the item that holds this very value. this used to remove the first item that
    // compares as equal, which for a list sorted by priority is any item of the same
    // priority, not the one that was asked for.
    linked_item_t *item = self->base.head;
    while (item != NULL) {
        if (item->base.value == value) {
            try_fail(linklist_remove_item(&self->base, item));
            // the sortlist keeps a count of its own next to the one of the base list
            return __change_list_count(self, -1);
        }
        item = item->next;
    }

    return CODE_NOT_FOUND;
}

code_t extern sortlist_remove_all(sortlist_t *self, void *value) {
    if (self->compare == NULL) {
        return linklist_remove_all(&self->base, value);
    }

    linked_item_t *item = self->base.head;
    linked_item_t *next_item = NULL;
    datatype_comparison_t comparison = {
        .a = value,
        .b = NULL,
        .datatype = self->base.base.item_type.datatype
    };

    while (item != NULL) {
        comparison.b = item->base.value;
        next_item = item->next;
        if (self->compare(&comparison) == 0) {
            try_fail(linklist_remove_item(&self->base, item));
        }
        item = next_item;
    }

    return CODE_NOT_FOUND;
}

code_t sortlist_remove_at(sortlist_t *self, index_t index) {
    if (index >= self->count || index <= -self->count) {
        return error(CODE_OUT_OF_BOUNDS, "sortlist_remove_at: index out of bounds");
    }

    linked_item_t *item = NULL;

    if (index >= 0) {
        item = self->base.head;
        for (index_t i = 0; i < index; i++) {
            item = item->next;
        }
    } else {
        item = self->base.tail;
        for (index_t i = -1; i > index; i--) {
            item = item->prev;
        }
    }

    if (item == NULL) {
        return error(CODE_NOT_FOUND, "sortlist_remove_at: item is null");
    }

    try_fail(linklist_remove_item(&self->base, item));
    return __change_list_count(self, -1);
}

container_size_t sortlist_clear(sortlist_t *self) {
    return linklist_clear(&self->base);
}

void sortlist_dispose(sortlist_t *self) {
    linklist_dispose(&self->base);
    self->count = 0;
}


#undef CONTAINER_LOG
#define CONTAINER_LOG __CONTAINER_LOG_REVERT
#undef __CONTAINER_LOG_REVERT
