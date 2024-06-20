#include "t3/list.h"


static void __linked_item_reset(linked_item_t *item) {
    item->value = NULL;
    item->next = NULL;
    item->prev = NULL;
    item->flags = 0;
}

static void __linked_item_init(linked_item_t *item, void *container, void *value) {
    __linked_item_reset(item);
    item->container = container;
    item->value = value;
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
    list->count--;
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
    list->count++;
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
    list->count++;
}

static linked_item_t *__find_empty_item(linked_list_t *list) {
    // the tail is the last "user visible" item, so everything after it is considered empty
    linked_item_t *item = list->tail->next;

    if (item != NULL) {
        list->tail->next = item->next;
        item->next = NULL;
    } else {
        // if we don't have empty items, we need to create a new one
        item = talloc(sizeof(linked_item_t));
        if (item == NULL) {
            return NULL;
        }
        linked_item_init(item, list, NULL);
    }
    
    return item;

    // we probably shouldn't treat list items with null value as "empty" since
    // the user may legitimately want a NULL in their list
    // if (item == NULL) {
    //     item = talloc(sizeof(linked_item_t));
    //     linked_item_init(item, list, value);
    // } else {
    //     item->value = value;
    // }
    // linked_item_t *item = list->head;
    // while (item != NULL) {
    //     if (item->value == NULL) {
    //         return item;
    //     }
    //     item = item->next;
    // }
    // return NULL;
}

void linked_list_init(linked_list_t *list, list_len_tr init_item_count, bool auto_expand) {
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;

    linked_item_t **items = talloc(sizeof(linked_item_t) * init_item_count);
    for (slen_t i = 0; i < init_item_count; i++) {
        linked_item_t *item = items[i];

        __linked_item_init(item, list, NULL);
        __linked_list_append_empty(list, item);
    }
}

bool linked_list_remove_contains(linked_list_t *list, void *value) {
    linked_item_t *item = list->head;
    while (item != NULL) {
        if (item->value == value) {
            return true;
        }
        item = item->next;
    }
    return false;
}

list_len_tr linked_list_remove_all(linked_list_t *list, void *value) {
    slen_t count = 0;
    linked_item_t *item = list->head;
    while (item != NULL) {
        if (item->value == value) {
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

// enqueues an item to the end of the list ensuring that the order is preserved chronologically
code_t linked_list_enqueue(linked_list_t *list, void *value) {
    linked_item_t *item = __find_empty_item(list);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->value = value;

    __linked_list_insert_item_after(list, list->tail, item);

    // if (list->head == NULL) {
    //     // first user item
    //     list->head = item;
    //     if (list->tail != NULL) {
    //         // we have empties at the end, preserve them
    //         list->head->next = list->tail;
    //     }
    //     list->tail = list->head;
    // } else {
    //     item->next = list->tail->next; // empty's
    //     list->tail->next = item;
    //     item->prev = list->tail;
    //     list->tail = item;
    // }

    // list->count++;

    return CODE_SUCCESS;
}

void *linked_list_dequeue(linked_list_t *list) {
    if (list->head == NULL) {
        return NULL;
    }

    linked_item_t *item = __linked_list_remove_head(list);
    void *value = item->value;
    __linked_list_append_empty(list, item);

    return value;
}

// pushes an item to the front of the stack ensuring that the last item pushed is the next item popped
code_t linked_list_push(linked_list_t *list, void *value) {
    linked_item_t *item = __find_empty_item(list);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->value = value;

    __linked_list_insert_item_before(list, list->head, item);

    return CODE_SUCCESS;
}

void *linked_list_pop(linked_list_t *list) {
    if (list->head == NULL) {
        return NULL;
    }

    linked_item_t *item = __linked_list_remove_head(list);
    void *value = item->value;
    __linked_list_append_empty(list, item);

    return value;
}