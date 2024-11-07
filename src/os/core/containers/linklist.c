#include "t3/containers/linklist.h"


#define LINKED_ITEM_SIZE sizeof(linked_item_t)



static void __linked_item_reset(linked_item_t *item) {
    container_item_reset(&item->base);
    item->next = NULL;
    item->prev = NULL;
}

static void __linked_item_init(linked_item_t *item, void *container, void *value) {
    // container_item_init(&item->base, container, value);
    item->next = NULL;
    item->prev = NULL;
}

static linked_item_t *__linklist_remove_item(linklist_t *list, linked_item_t *item) {
    if (list->head == item && list->tail == item) {
        // if the head and tail are the same item, this is the only item in the list
        list->head = NULL;
        list->tail = list->tail->next;

    } else if (list->head == item) {
        list->head = item->next;
    } else if (list->tail == item) {
        if (item->prev == NULL) {
            // if the tail has no previous item, we shouldn't be removing it
            // this indicates that there are no items in the list
            // or the list is in an invalid state...
            warn("tail item has no previous item");
            // remove/reassign the tail to try and recover...
            list->tail = item->next;
        } else {
            list->tail = item->prev;
            list->tail->next = item->next; // preserve empty values
        }
    } else {
        // if the item is not the head or tail, it must be in the middle of the list
        // stitch together any items before and after the item to remove it
        if (item->prev != NULL) {
            item->prev->next = item->next;
        }
        if (item->next != NULL) {
            item->next->prev = item->prev;
        }
    }

    // once removed the item should not retain it's previous place
    item->next = NULL;
    item->prev = NULL;
    
    list->base.capacity--;
    return item;
}

static code_t __linklist_append_empty(linklist_t *list, linked_item_t *item) {
    __linked_item_reset(item);

    if (list->tail == NULL) {
        list->tail = item;
    } else {
        linked_item_t *end = list->tail;
        int i = 0;

        while (end != NULL) {
            if (end->next == NULL) {
                break;
            }
            end = end->next;
            i++;

            if (i >= list->base.capacity) {

                // something went wrong and we can't find the end... 
                // just insert after the tail to try and recover
                item->next = list->tail->next;
                list->tail->next = item;
                return error(CODE_INVALID_STATE, "failed to find end of list");
            }
        }

        end->next = item;
    }
    return CODE_SUCCESS;
}


static void __linklist_expand(linklist_t *self, container_size_tr add_size) {
    container_size_tr prev_size = self->base.capacity;
    code_t result = container_expand(&self->base, self->base.capacity + add_size);

    if (FAILURE) {
        error(result, "failed to expand linklist '%s'", debug_name_get(&self->base));
    } else {
        for (slen_t i = prev_size; i < self->base.capacity; i++) {
            linked_item_t *item = &((linked_item_t *)self->base.items)[i];

            __linked_item_init(item, self, NULL);
            try(__linklist_append_empty(self, item));
        }
    }

    // linked_item_t **items = talloc(LINKED_ITEM_SIZE * add_size);
    // for (slen_t i = 0; i < add_size; i++) {
    //     linked_item_t *item = items[i];

    //     __linked_item_init(item, self, NULL);
    //     __linklist_append_empty(self, item);
    // }
}

// finds the first empty item in the list, removes it from where it is in the list, and returns it
// the item must be added back to the list after it is used or it will will be lost (to the linklist)
static linked_item_t *__find_empty_item(linklist_t *self) {
    // the tail is the last "user visible" item, so everything after it is considered empty
    if (self->head == NULL && self->tail == NULL) {
        // if head and tail are empty, the list capacity is 0
        return NULL;
    } 
    // else if (self->head == NULL) {
    //     // if only the head is empty, the capacity is > 0 but no items have been assigned
    //     // move the tail to the head and NULL out the tail to indicate that we only have 1 item
    //     self->head = self->tail;
    //     self->tail = NULL;
    //     return self->head;
    // } else if (self->tail == NULL) {
    //     // if only the tail is empty, the capacity is > 0 and at least 1 item has been assigned
    //     // the head contains the rest of the empty items, so move those back to the tail now
    //     self->tail = self->head->next;
    //     self->head->next = NULL;
    //     return self->tail;
    // }
    
    linked_item_t *item = self->tail->next;

    // if both head and tail are not empty, the list has at least 1 item
    // find the first empty item in the list and return it
    // empty items start from the tail->next
    if (self->tail->prev == NULL) {
        // if the tail has no previous item, it's not part of the list and is
        // the first empty item
        item = self->tail;
        self->tail = item->next;
        self->tail->prev = NULL; // should already be null
    } else {
        // otherwise the tail is part of the list and the first empty is it's next item
        item = self->tail->next;
        self->tail->next = item->next;
    }

    if (item != NULL) {
        item->next = NULL;
        item->prev = NULL; // should already be null
    } else {
        // if there are no empty items, try to expand the list and return the first empty item
        if (has_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND)) {
            __linklist_expand(self, self->base.capacity);
            item = self->tail->next;

            if (item == NULL) {
                error(CODE_ALLOC_FAIL, "failed to alloc new empty item");
            }
        } else {
            error(CODE_INSUFFICIENT_SPACE, "no empty items available");
        }
    }
    
    return item;
}

static void __assign_head(linklist_t *list, linked_item_t *item) {
    if (list->head == NULL) {
        list->head = item;
        list->head->next = list->tail;
    } else {
        item->next = list->head;
        list->head->prev = item;
        list->head = item;
    }
    list->head->prev = NULL;
    set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
}

static void __assign_tail(linklist_t *list, linked_item_t *item) {
    if (list->tail == NULL ) {
        list->tail = item;
        list->tail->prev = list->head;
    } else {
        item->prev = list->tail;
        list->tail->next = item;
        list->tail = item;
    }
    set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
}

static void __prepend_head(linklist_t *list, linked_item_t *new_item) {
    // insert new_item at the head of the list
    if (list->head != NULL) {
        new_item->next = list->head;
        list->head->prev = new_item;

        if (list->head == list->tail) {
            // head will automatically become tail in this scenario, no need to to anything
        }
    } else {
        // leave tail alone until there is a real second item?
        // should be the only real item in the list, insert it as the head and tail
        new_item->next = list->tail; // preserve any empty records at the end
        list->tail = new_item; // when head == tail it indicates the list has only 1 item, and there is no tail yet
    }
    
    new_item->prev = NULL;
    list->head = new_item;
}

static void __append_tail(linklist_t *list, linked_item_t *new_item) {
    // append item at end of list
    if (list->head == NULL) {
        // if there's no head, there's no tail, so set new_item as head
        __prepend_head(list, new_item);
    } else if (list->tail != NULL) {
        if (list->tail == list->head) {
            // only 1 item in list (head), set new_item as tail
            new_item->prev = list->head;
            new_item->next = list->tail->next;
            list->tail = new_item;
            list->head->next = new_item;
        } else if (list->tail->base.value == NULL) {
             // is the first empty item, should also mean no head yet...
            if (list->head == NULL) {
                __prepend_head(list, new_item);
            } else {
                new_item->next = list->tail;
                list->tail->prev = NULL;
                list->tail = new_item;
            }
        } else {
            new_item->prev = list->tail;
            new_item->next = list->tail->next;
            list->tail->next = new_item;
            list->tail = new_item;
        }
    } else {
        if (list->head != NULL) {
            new_item->prev = list->head;
            new_item->next = list->head->next;
            list->head->next = new_item;
        } else {
            // if there's no head or tail it's the first item and should be the head
            __prepend_head(list, new_item);
        }
    }
}

static void __linklist_insert_item_after(linklist_t *list, linked_item_t *after_item, linked_item_t *new_item) {
    if (list->head == NULL) {
        __prepend_head(list, new_item);
    } else if (after_item == NULL || after_item == list->tail) {
        __append_tail(list, new_item);
    } else {
        new_item->prev = after_item;
        new_item->next = after_item->next;
        after_item->next = new_item;

        if (after_item == list->head && list->head == list->tail) {
            // only one item (head/tail) and we're inserting after it so new_item becomes the tail
            list->tail = new_item;
        }
        
        if (new_item->next != NULL) {
            new_item->next->prev = new_item;
        }
        if (after_item == list->tail) {
            list->tail = new_item;
        }
    }
    list->base.capacity++;
}

static void __linklist_insert_item_before(linklist_t *list, linked_item_t *before_item, linked_item_t *new_item) {
    if (before_item == NULL || list->head == NULL) {
        __prepend_head(list, new_item);
    } else {
        if (before_item == list->tail && list->head == list->tail) {
            // only 1 item in list and we're inserting before the head, so the head becomes the tail
            new_item->next = list->tail; // also head
            list->tail->prev = new_item;
            list->head = new_item;
            new_item->prev = NULL;
            
            // new_item->next = list->tail->next;
            // list->tail = new_item;
            // list->head->next = new_item;
            // new_item->prev = list->head;
            // if (new_item->next->prev) {
            //     new_item->next->prev = new_item;
            // }
        } else {
            new_item->next = before_item;
            new_item->prev = before_item->prev;
            before_item->prev = new_item;
            
            if (new_item->prev != NULL) {
                new_item->prev->next = new_item;
            }
            if (list->head == before_item) {
                list->head = new_item;
            }
        }
    }
    list->base.capacity++;
}


linked_item_t *linklist_insert_before(linklist_t *list, linked_item_t *before_item, void *new_item) {
    linked_item_t *empty = __find_empty_item(list);
    
    if (empty != NULL) {
        empty->base.value = new_item;

        __linklist_insert_item_before(list, before_item, empty);
    }

    return empty;
}

linked_item_t *linklist_insert_after(linklist_t *list, linked_item_t *after_item, void *new_item) {
    linked_item_t *empty = __find_empty_item(list);
    
    if (empty != NULL) {
        empty->base.value = new_item;
        
        __linklist_insert_item_after(list, after_item, empty);
    }

    return empty;
}

linklist_t *linklist_create(container_size_tr init_item_count, bool auto_expand) {
    linklist_t *list = mem.alloc0(sizeof(linklist_t));
    if (list != NULL) {
        linklist_init(list, init_item_count, auto_expand);
    }
    return list;

}

typedef struct {
    container_size_tr init_count;
    linked_item_t *init_items;
    bool auto_expand;
    linklist_type_t type;
} linklist_create_args_t;

void linklist_init(linklist_t *list, container_size_tr init_item_count, bool auto_expand) {
    linklist_inherit(list, LINKLIST_TYPE_NORMAL, init_item_count, auto_expand);
}

void linklist_inherit(linklist_t *list, linklist_type_t type, container_size_tr init_item_count, bool auto_expand) {
    container_init(&list->base, type, LINKED_ITEM_SIZE, auto_expand);
    list->head = NULL;
    list->tail = NULL;

    if (init_item_count > 0) {
        __linklist_expand(list, init_item_count);
    }
}

bool linklist_remove_contains(linklist_t *list, void *value) {
    linked_item_t *item = list->head;
    while (item != NULL) {
        if (item->base.value == value) {
            return true;
        }
        item = item->next;
    }
    return false;
}

container_size_tr linklist_remove_all(linklist_t *list, void *value) {
    slen_t count = 0;
    linked_item_t *item = list->head;
    while (item != NULL) {
        if (item->base.value == value) {
            linked_item_t *next = item->next;
            __linklist_remove_item(list, item);
            try(__linklist_append_empty(list, item));
            item = next;
            count++;
        } else {
            item = item->next;
        }
    }
    return count;
}

static void __linked_item_set_user_flags(linked_item_t *item, item_flags_tr flags) {
    // TODO: validate flags are valid?
    item->base.flags |= (flags & LIST_ITEM_FLAG_MASK);
}

// enqueues an item to the end of the list ensuring that the order is preserved chronologically
code_t linklist_enqueue(linklist_t *list, void *value, item_flags_tr flags) {
    linked_item_t *item = __find_empty_item(list);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->base.value = value;
    __linked_item_set_user_flags(item, flags);

    __linklist_insert_item_after(list, list->tail, item);

    return CODE_SUCCESS;
}

void *linklist_dequeue(linklist_t *list, item_flags_tr *out_flags) {
    if (list->head == NULL) {
        return NULL;
    }

    linked_item_t *item = __linklist_remove_item(list, list->head);
    void *value = item->base.value;
    if (out_flags != NULL) {
        *out_flags = item->base.flags;
    }
    try(__linklist_append_empty(list, item));

    return value;
}

// pushes an item to the front of the stack ensuring that the last item pushed is the next item popped
code_t linklist_push(linklist_t *list, void *value, item_flags_tr flags) {
    linked_item_t *item = __find_empty_item(list);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->base.value = value;
    __linked_item_set_user_flags(item, flags);

    __linklist_insert_item_before(list, list->head, item);

    return CODE_SUCCESS;
}

void *linklist_pop(linklist_t *list, item_flags_tr *out_flags) {
    if (list->head == NULL) {
        return NULL;
    }

    linked_item_t *item = __linklist_remove_item(list, list->head);
    void *value = item->base.value;
    if (out_flags != NULL) {
        *out_flags = item->base.flags;
    }
    try(__linklist_append_empty(list, item));

    return value;
}

container_size_tr linklist_clear(linklist_t *list) {
    container_size_tr count = 0;

    while (list->head != NULL) {
        __linklist_remove_item(list, list->head);
        count++;
    }
    
    return count;
}


void linklist_dispose(linklist_t *list) {
    container_dispose(&list->base);

    // linked_item_t *item = list->head;
    // while (item!= NULL) {
    //     // TODO: linked_item_dispose? base_item_dispose?
    //     linked_item_t *next = item->next;
    //     mem.free(item);
    //     item = next;
    // }
    list->base.mem->free(list);
}

