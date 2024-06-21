#include "t3/containers/list.h"


#define LINKED_ITEM_SIZE sizeof(linked_item_t)

static void __linked_item_reset(linked_item_t *item) {
    container_item_reset(&item->base);
    item->next = NULL;
    item->prev = NULL;
}

static void __linked_item_init(linked_item_t *item, void *container, void *value) {
    container_item_init(&item->base, container, value);
    item->next = NULL;
    item->prev = NULL;
}

static linked_item_t *__linked_list_remove_item(linked_list_t *list, linked_item_t *item) {
    if (item->prev != NULL) {
        item->prev->next = item->next;
    }
    if (item->next != NULL) {
        item->next->prev = item->prev;
    }
    if (list->head == item) {
        list->head = item->next;
    }
    if (list->tail == item) {
        list->tail = item->prev;
        list->tail->next = item->next; // preserve empty values
    }
    list->base.count--;
    return item;
}

static linked_item_t *__linked_list_remove_head(linked_list_t *list) {
    return __linked_list_remove_item(list, list->head);
}

static linked_item_t *__linked_list_remove_tail(linked_list_t *list) {
    return __linked_list_remove_item(list, list->tail);
}

static void __linked_list_append_empty(linked_list_t *list, linked_item_t *item) {
    __linked_item_reset(item);

    if (list->tail == NULL) {
        list->tail = item;
    } else {
        linked_item_t *end = list->tail;

        while (end != NULL) {
            if (end->next == NULL) {
                break;
            }
            end = end->next;
        }

        end->next = item;
    }
}

static void __insert_first_item(linked_list_t *list, linked_item_t *new_item) {
    // first item in list
    if (list->head == NULL && list->tail != NULL) {
        new_item->next = list->tail->next; // preserve any empty records at the end
    } else {
        new_item->next = NULL;
    }
    new_item->prev = NULL;
    list->head = new_item;
    list->tail = new_item;
}

static void __linked_list_insert_item_after(linked_list_t *list, linked_item_t *after_item, linked_item_t *new_item) {
    if (after_item == NULL) {
        __insert_first_item(list, new_item);
    } else {
        new_item->prev = after_item;
        new_item->next = after_item->next;
        after_item->next = new_item;
        if (new_item->next != NULL) {
            new_item->next->prev = new_item;
        }
        if (after_item == list->tail) {
            list->tail = new_item;
        }
    }
    list->base.count++;
}

static void __linked_list_insert_item_before(linked_list_t *list, linked_item_t *before_item, linked_item_t *new_item) {
    if (before_item == NULL) {
        __insert_first_item(list, new_item);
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
    list->base.count++;
}

static void __linked_list_expand(linked_list_t *self, container_size_tr add_size) {
    container_size_tr prev_size = self->base.count;

    if (container_expand(&self->base, self->base.count + add_size)) {
        for (slen_t i = prev_size; i < self->base.count; i++) {
            linked_item_t *item = &((linked_item_t *)self->base.items)[i];

            __linked_item_init(item, self, NULL);
            __linked_list_append_empty(self, item);
        }
    }

    // linked_item_t **items = talloc(LINKED_ITEM_SIZE * add_size);
    // for (slen_t i = 0; i < add_size; i++) {
    //     linked_item_t *item = items[i];

    //     __linked_item_init(item, self, NULL);
    //     __linked_list_append_empty(self, item);
    // }
}

static linked_item_t *__find_empty_item(linked_list_t *self) {
    // the tail is the last "user visible" item, so everything after it is considered empty
    linked_item_t *item = self->tail->next;

    if (item != NULL) {
        self->tail->next = item->next;
        item->next = NULL;
    } else {
        if (has_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND)) {
            __linked_list_expand(self, self->base.count);
            item = self->tail->next;
        //     item = talloc(sizeof(linked_item_t));
        //     if (item == NULL) {
        //         return NULL;
        //     }
        //     linked_item_init(item, list, NULL);
        }
    }
    
    return item;
}

void linked_list_init(linked_list_t *list, container_size_tr init_item_count, bool auto_expand) {
    container_init(&list->base, LINKED_ITEM_SIZE);
    list->head = NULL;
    list->tail = NULL;

    if (init_item_count > 0) {
        __linked_list_expand(list, init_item_count);
    }
}

bool linked_list_remove_contains(linked_list_t *list, void *value) {
    linked_item_t *item = list->head;
    while (item != NULL) {
        if (item->base.value == value) {
            return true;
        }
        item = item->next;
    }
    return false;
}

container_size_tr linked_list_remove_all(linked_list_t *list, void *value) {
    slen_t count = 0;
    linked_item_t *item = list->head;
    while (item != NULL) {
        if (item->base.value == value) {
            linked_item_t *next = item->next;
            __linked_list_remove_item(list, item);
            __linked_list_append_empty(list, item);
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
code_t linked_list_enqueue(linked_list_t *list, void *value, item_flags_tr flags) {
    linked_item_t *item = __find_empty_item(list);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->base.value = value;
    __linked_item_set_user_flags(item, flags);

    __linked_list_insert_item_after(list, list->tail, item);

    return CODE_SUCCESS;
}

void *linked_list_dequeue(linked_list_t *list, item_flags_tr *out_flags) {
    if (list->head == NULL) {
        return NULL;
    }

    linked_item_t *item = __linked_list_remove_head(list);
    void *value = item->base.value;
    *out_flags = item->base.flags;
    __linked_list_append_empty(list, item);

    return value;
}

// pushes an item to the front of the stack ensuring that the last item pushed is the next item popped
code_t linked_list_push(linked_list_t *list, void *value, item_flags_tr flags) {
    linked_item_t *item = __find_empty_item(list);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->base.value = value;
    __linked_item_set_user_flags(item, flags);

    __linked_list_insert_item_before(list, list->head, item);

    return CODE_SUCCESS;
}

void *linked_list_pop(linked_list_t *list, item_flags_tr *out_flags) {
    if (list->head == NULL) {
        return NULL;
    }

    linked_item_t *item = __linked_list_remove_head(list);
    void *value = item->base.value;
    *out_flags = item->base.flags;
    __linked_list_append_empty(list, item);

    return value;
}