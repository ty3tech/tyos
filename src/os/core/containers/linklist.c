#include "t3/containers/linklist.h"


#define LINKED_ITEM_SIZE sizeof(linked_item_t)
#define VALIDATE_BEFORE 1
#define VALIDATE_AFTER 1
#define LINKLIST_LOG_COUNT 0

static code_t __validate_list_state(linklist_t *list, int retry_count);
static bool __is_item_empty(linklist_t *self, linked_item_t *item);
static linked_item_t *__find_start(linklist_t *self, linked_item_t *end_item);
static linked_item_t *__find_end(linklist_t *self, linked_item_t *start_item);
static code_t __linklist_append_empty(linklist_t *list, linked_item_t *item);
static linked_item_t *__linklist_remove_item(linklist_t *list, linked_item_t *item);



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

static linked_item_t *__find_end(linklist_t *self, linked_item_t *start_item) {
    linked_item_t *search = start_item;
    while (search != NULL) {
        if (search->next == NULL) {
            break;
        }
        search = search->next;
    }

    if (search == NULL) {
        error(CODE_INVALID_STATE, "%s: %s - failed to find end of list starting from item %p", 
            debug_name_get(&self->base), __func__, start_item);

    }
    return search;
}

static linked_item_t *__find_start(linklist_t *self, linked_item_t *end_item) {
    linked_item_t *search = end_item;
    while (search != NULL) {
        if (search->prev == NULL) {
            break;
        }
        search = search->prev;
    }

    if (search == NULL) {
        error(CODE_INVALID_STATE, "%s: %s - failed to find start of list starting from item %p", 
            debug_name_get(&self->base), __func__, end_item);

    }
    return search;
}

static void __change_list_count(linklist_t *list, int change) {
    if (change < 0 && list->count < abs(change)) {
        error(CODE_INVALID_STATE, "%s: changing list count by %d would result in negative count", 
            debug_name_get(&list->base), change);
        list->count = 0;
    } else {
#if LINKLIST_LOG_COUNT
        debug("%s: changing list count by %d from %i to %i", 
            debug_name_get(&list->base), change, list->count, (list->count + change));
#endif
        list->count += change;
    }
}

static bool __is_item_empty(linklist_t *self, linked_item_t *item) {
    // search for the item in the empty list
    linked_item_t *search = self->empty;
    while (search != NULL) {
        if (search == item) {
            set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, true);
            return true;
        }
        search = search->next;
    }

    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, false);
    return false;
}

static linked_item_t *__linklist_remove_item(linklist_t *list, linked_item_t *item) {
#if VALIDATE_BEFORE
    code_t result = __validate_list_state(list, 0);
    if (!SUCCESS) {
        return NULL;
    }
#else
    code_t result = CODE_SUCCESS;
#endif

    if (!SUCCESS) {
        return NULL;
    }

    if (item == NULL || (list->head == NULL && list->tail == NULL)) {
        return NULL;
    }
    
    if (list->head == item && list->tail == item) {
        // if the head and tail are the same item, this is the only item in the list
        list->head = NULL;
        list->tail = NULL;
        set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
        set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
    } else if (list->head == item) {
        list->head = item->next;
        if (list->head == NULL) {
            // if the head has no next item, it shouldn't be removed
            // this indicates that there are no items in the list
            // or the list is in an invalid state...
            error(CODE_INVALID_STATE, "%s: head item has no next item but head != tail", debug_name_get(&list->base));
            // remove/reassign the head to try and recover?...
            list->head = list->tail;
        } else {
            list->head->prev = NULL;
            set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
            if (list->head == list->tail) {
                // there were only 2 items (head and tail) and we just removed the head, so 
                // the tail should now be the head. shouldn't need to do anything here?...
            }
        }
    } else if (list->tail == item) {
        if (item->prev == NULL) {
            // if the tail has no previous item, we shouldn't be removing it
            // this indicates that there are no items in the list
            // or the list is in an invalid state...
            error(CODE_INVALID_STATE, "%s: tail has no prev item but head != tail", debug_name_get(&list->base));
            // remove/reassign the tail to try and recover...
            list->tail = list->head;
        } else {
            list->tail = item->prev;
            set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            if (list->head == list->tail) {
                // there were only 2 items (head and tail) and we just removed the head, so 
                // the tail should now be the head. shouldn't need to do anything here?...
            }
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

    __change_list_count(list, -1);

#if VALIDATE_AFTER
    __validate_list_state(list, 0);
#endif

    return item;
}

static code_t __linklist_append_empty(linklist_t *list, linked_item_t *item) {
    // once removed the item should not retain it's previous place
#if VALIDATE_BEFORE
    code_t result = __validate_list_state(list, 0);
    if (!SUCCESS) {
        return result;
    }
#else
    code_t result = CODE_SUCCESS;
#endif

    __linked_item_reset(item);

    set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
    set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, true);

    if (list->empty == NULL) {
        list->empty = item;
    } else {
        linked_item_t *end = __find_end(list, list->empty);

        if (end != NULL) {
            end->next = item;
        } else {
            list->empty->next = item;
            result = error(CODE_INVALID_STATE, "%s: failed to find end of empty list", debug_name_get(&list->base));
        }
    }

#if VALIDATE_AFTER
    return __validate_list_state(list, 0);
#else
    return result;
#endif
}


static void __linklist_expand(linklist_t *self, container_size_tr add_size) {
    container_size_tr prev_size = self->base.capacity;
    code_t result = container_expand(&self->base, add_size);

    if (FAILURE) {
        error(result, "failed to expand linklist '%s'", debug_name_get(&self->base));
    } else {
        for (slen_t i = prev_size; i < self->base.capacity; i++) {
            linked_item_t *item = &((linked_item_t *)self->base.items)[i];

            __linked_item_init(item, self, NULL);
            try(__linklist_append_empty(self, item));
        }
    }
}

// finds the first empty item in the list, removes it from where it is in the list, and returns it
// the item must be added back to the list after it is used or it will will be lost (to the linklist)
static linked_item_t *__find_empty_item(linklist_t *self) {
    if (self->empty == NULL) {
        return NULL;
    } else {
        linked_item_t *item = self->empty;
        self->empty = item->next;
        item->next = NULL;
        item->prev = NULL;
        set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, false);
        return item;
    }
}

static void __prepend_head(linklist_t *list, linked_item_t *new_item) {
    // insert new_item at the head of the list
    if (list->head == NULL) {
        // first item being added
        list->head = new_item;
        list->tail = new_item;
        // head also becomes the tail when there's only 1 item
        set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
    } else if (list->head == list->tail) {
        // only 1 item in list
        set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, false);
        new_item->next = list->head;
        list->head->prev = new_item;
        list->head = new_item;
    } else {
        if (list->head->next == NULL) {
            // only 2 items in list, should have been caught by the above case
            error(CODE_INVALID_STATE, "%s: head has no next item but head != tail", debug_name_get(&list->base));
            if (list->tail != NULL) {
                // if there's already a tail, preserve it and add the head just before it?
                // or should head become the tail?
                // this should never happen...
                if (list->tail->prev == NULL) {
                    // if there's no prev for the tail, set the head as the prev
                    error(CODE_INVALID_STATE, "%s: tail has no prev but head != tail", debug_name_get(&list->base));
                    list->head->prev = new_item;
                } else {
                    list->head->prev = list->tail->prev;
                }
                list->tail->prev = list->head;
                list->head->next = list->tail;
            } else {
                // if there's no tail, set the tail to the head and set the head to the new item
                list->tail = list->head;
                set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            }
            set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, false);
            new_item->next = list->head;
            list->head = new_item;
        } else {
            // normal case - simply shuffle everything forward and reassign head
            set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, false);
            new_item->next = list->head;
            list->head->prev = new_item;
            list->head = new_item;
        }
    }
    set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
    __change_list_count(list, 1);
}

static void __append_tail(linklist_t *list, linked_item_t *new_item) {
    // append item at end of list
    if (list->head == NULL) {
        // if there's no head, there's no tail, so set new_item as head instead
        // (which will also set it as the tail)
        __prepend_head(list, new_item);
    } else {
        if (list->tail == list->head) {
            // only 1 item in list, it is head and tail, so replace tail with new_item and link to head
            set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, false);
            list->tail = new_item;
            list->tail->prev = list->head;
            list->head->next = list->tail;
        } else {
            if (list->tail == NULL) {
                // should never reach a case where tail is NULL and head is not...
                error(CODE_INVALID_STATE, "%s: __append_tail but tail is NULL and head is not");
                list->tail = new_item;
                list->tail->prev = __find_end(list, list->head);

                if (list->tail->prev == NULL) {
                    // if there's no prev for the tail, set the head as the prev
                    list->tail->prev = list->head;
                }
            } else {
                // normal case - append new_item to the end of the list
                set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, false);
                new_item->prev = list->tail;
                list->tail->next = new_item;
                list->tail = new_item;
            }
        }
        set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
        __change_list_count(list, 1);
    }
}

#define MAX_VALIDATE_RETRIES 3

static code_t __validate_list_state(linklist_t *list, int retry_count) {
    if (retry_count >= MAX_VALIDATE_RETRIES) {
        return error(CODE_INVALID_STATE, "%s: failed to validate list state after " STR(MAX_VALIDATE_RETRIES) " tries", debug_name_get(&list->base));
    } else if (retry_count > 0) {
        debug("%s: retrying list state validation after %d tries", debug_name_get(&list->base), retry_count);
    }

    if (list->head == NULL && list->tail == NULL) {
        // empty list, nothing to validate
        if (list->count != 0) {
            error(CODE_INVALID_STATE, "%s: item count %d does not match expected count 0", debug_name_get(&list->base), list->count);
            __change_list_count(list, -list->count);
            return __validate_list_state(list, ++retry_count);
        }
    } else if (list->head == NULL && list->tail != NULL) {
        // there shouldn't be a tail if there's no head
        error(CODE_INVALID_STATE, "%s: head is NULL but tail is not", debug_name_get(&list->base));
        if (__is_item_empty(list, list->tail)) {
            list->tail = NULL;
        } else {
            // if the tail is not in the empty list, we should promote it to the head
            list->head = __find_start(list, list->tail);
            if (list->head == NULL) {
                list->head = list->tail;
                set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
                set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            }
        }
        return __validate_list_state(list, ++retry_count);
    } else if (list->tail == NULL && list->head != NULL) {
            // should never reach a case where tail is NULL and head is not...
            error(CODE_INVALID_STATE, "%s: tail is NULL but head is not", debug_name_get(&list->base));
            list->tail = __find_end(list, list->head);
            if (list->tail == NULL) {
                list->tail = list->head;
            }
            // try again after attempting to fix the list
            return __validate_list_state(list, ++retry_count);
    } else if (list->head == list->tail) {
        // cases where we have at least 1 item (head and tail are not NULL)
        // only 1 item in list
        if (list->head->next != NULL) {
            error(CODE_INVALID_STATE, "%s: head has next item but head == tail", debug_name_get(&list->base));
            // what to do here, remove the next item? or connect it to tail?
            // if we remove the next item it may be lost...
            // if we connect it to tail, it may be duplicated...
            // check empty list and see if it exists there?
            if (__is_item_empty(list, list->head->next)) {
                list->head->next = NULL;
            } else {
                // if the next item is not in the empty list, it's probably in the list
                // and we should connect it to the tail
                list->head->next->next = __find_start(list, list->tail);
                if (list->head->next->next == NULL) {
                    list->head->next->next = list->tail;
                }
            }
            return __validate_list_state(list, ++retry_count);
        } else if (list->tail->prev != NULL) {
            error(CODE_INVALID_STATE, "%s: tail has prev item but head == tail", debug_name_get(&list->base));
            // same as above state, but for the tail
            if (__is_item_empty(list, list->tail->prev)) {
                list->tail->prev = NULL;
            } else {
                list->tail->prev->prev = __find_end(list, list->head);
                if (list->tail->prev->prev == NULL) {
                    list->tail->prev->prev = list->head;
                }
            }
            return __validate_list_state(list, ++retry_count);
        } else {
            // so far valid 1 item state, check if it's marked as head and tail and count agrees
            bool retry = false;
            if (!has_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD)) {
                error(CODE_INVALID_STATE, "%s: item %p is marked as head but is not the head", debug_name_get(&list->base), list->head);
                set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
                retry = true;
            }
            if (!has_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL)) {
                error(CODE_INVALID_STATE, "%s: item %p is marked as tail but is not the tail", debug_name_get(&list->base), list->tail);
                set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
                retry = true;
            }
            if (list->count != 1) {
                error(CODE_INVALID_STATE, "%s: item count %d does not match expected count 1", debug_name_get(&list->base), list->count);
                __change_list_count(list,  -(list->count - 1));
                retry = true;
            }

            if (retry) {
                return __validate_list_state(list, ++retry_count);
            }
        }
    } else {
        // all other cases where we have at least 2 items (head and tail are not NULL)
        if (list->head->next == NULL) {
            // either there's only 1 item in list, but previous case should have caught this,
            // or the list is in an invalid state...
            error(CODE_INVALID_STATE, "%s: head has no next item but head != tail", debug_name_get(&list->base));
            if (list->tail != NULL) {
                // if there's already a tail, preserve it and add the head just
                if (list->tail->prev != NULL) {
                    list->head->next = list->tail->prev;
                } else {
                    list->head->next = list->tail;
                }
            } else {
                // if there's no tail, set head as tail and retry the insert
                list->tail = list->head;
            }
            // try again after attempting to fix the list
            return __validate_list_state(list, ++retry_count);
        } else if (list->tail->prev == NULL) {
            // same as above, seems the list is in a bad state...
            error(CODE_INVALID_STATE, "%s: tail has no prev item but head != tail", debug_name_get(&list->base));
            list->tail->prev = __find_end(list, list->head);
            if (list->tail->prev == NULL) {
                // if we don't find the end, set the head as the prev, meaning 1 item in list
                list->tail->prev = list->head;
            }
            // try again after attempting to fix the list
            return __validate_list_state(list, ++retry_count);
        } else if (!has_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD)) {
            error(CODE_INVALID_STATE, "%s: head is not marked as head", debug_name_get(&list->base));
            set_flags(list->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
            return __validate_list_state(list, ++retry_count);
        } else if (!has_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL)) {
            error(CODE_INVALID_STATE, "%s: tail is not marked as tail", debug_name_get(&list->base));
            set_flags(list->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            return __validate_list_state(list, ++retry_count);
        } else {
            bool retry = false;
            container_size_t item_count = 2; // head and tail
            container_size_t empty_count = 0;
            linked_item_t *item = list->head->next;
            while (item != NULL && item != list->tail) {
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_HEAD)) {
                    error(CODE_INVALID_STATE, "%s: item %p is marked as head but is not the head", debug_name_get(&list->base), item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
                    retry = true;
                }
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_TAIL)) {
                    error(CODE_INVALID_STATE, "%s: item %p is marked as tail but is not the tail", debug_name_get(&list->base), item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
                    retry = true;
                }
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY)) {
                    error(CODE_INVALID_STATE, "%s: item %p is marked as empty but is not in the empty list", debug_name_get(&list->base), item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, false);
                    retry = true;
                }
                item = item->next;
                item_count++;
            }
            
            item = list->empty;
            while (item != NULL) {
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_HEAD)) {
                    error(CODE_INVALID_STATE, "%s: item %p is marked as head but is not the head", debug_name_get(&list->base), item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
                    retry = true;
                }
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_TAIL)) {
                    error(CODE_INVALID_STATE, "%s: item %p is marked as tail but is not the tail", debug_name_get(&list->base), item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
                    retry = true;
                }
                if (!has_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY)) {
                    error(CODE_INVALID_STATE, "%s: item %p is in empty list but not marked as empty", debug_name_get(&list->base), item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, true);
                    retry = true;
                }
                item = item->next;
                empty_count++;
            }

            container_size_t total_count = item_count + empty_count;
            if (total_count != list->base.capacity) {
                error(CODE_INVALID_STATE, "%s: item_count %d + empty_count %d does not match capacity %d", debug_name_get(&list->base), item_count, empty_count, list->base.capacity);
                // TODO: fix by searching through base container items and finding the missing items?
                // retry = true;
            }

            if (retry) {
                return __validate_list_state(list, ++retry_count);
            }
        }
    }
    return CODE_SUCCESS;
}

static code_t __linklist_insert_item_after(linklist_t *list, linked_item_t *after_item, linked_item_t *new_item) {
#if VALIDATE_BEFORE
    code_t result = __validate_list_state(list, 0);
    if (!SUCCESS) {
        return result;
    }
#else
    code_t result = CODE_SUCCESS;
#endif

    if (!SUCCESS) {
        return result;
    }

    if (list->head == NULL) {
        // empty list, add new_item as the head
        __prepend_head(list, new_item);
    } else if (list->head == list->tail) {
        // only 1 item in list
        __append_tail(list, new_item);
    } else if (after_item == NULL || after_item == list->tail) {
        __append_tail(list, new_item);
    } else {
        new_item->prev = after_item;
        new_item->next = after_item->next;
        after_item->next = new_item;

        if (new_item->next != NULL) {
            new_item->next->prev = new_item;
        }
        
        __change_list_count(list, 1);
    }

#if VALIDATE_AFTER
    return __validate_list_state(list, 0);
#else
    return result;
#endif
}

static code_t __linklist_insert_item_before(linklist_t *list, linked_item_t *before_item, linked_item_t *new_item) {
#if VALIDATE_BEFORE
    code_t result = __validate_list_state(list, 0);
    if (!SUCCESS) {
        return result;
    }
#else
    code_t result = CODE_SUCCESS;
#endif

    if (!SUCCESS) {
        return result;
    }

    if (list->head == NULL) {
        // empty list, add new_item as the head
        __prepend_head(list, new_item);
    } else if (list->head == list->tail) {
        // only 1 item in list
        __prepend_head(list, new_item);
    } else if (before_item == NULL || before_item == list->head) {
        __prepend_head(list, new_item);
    } else {
        new_item->next = before_item;
        new_item->prev = before_item->prev;
        before_item->prev = new_item;
        
        if (new_item->prev != NULL) {
            new_item->prev->next = new_item;
        }

        __change_list_count(list, 1);
    }

#if VALIDATE_AFTER
    return __validate_list_state(list, 0);
#else
    return result;
#endif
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

linklist_t *linklist_create(linklist_create_args_t *args) {
    if (args->mem == NULL) {
        args->mem = &mem;
    }
    linklist_t *list = args->mem->alloc0(sizeof(linklist_t));
    if (list != NULL) {
        linklist_init(list, args);
    }
    return list;
}

code_t linklist_init(linklist_t *list, linklist_create_args_t *args) {
    container_create_args_t base_args = CONTAINER_CREATE_ARGS_DEF();
    memccpy(&base_args.debug_name, args->debug_name, 0, sizeof(debug_name_t));
    base_args.auto_expand = args->auto_expand;
    base_args.container_type = args->type;
    base_args.item_size = LINKED_ITEM_SIZE;
    base_args.mem = args->mem;

    container_init(&list->base, &base_args);
    list->head = NULL;
    list->tail = NULL;
    list->empty = NULL;
    list->count = 0;

    if (args->init_capacity > 0) {
        __linklist_expand(list, args->init_capacity);
    }

    return CODE_SUCCESS;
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
    linked_item_t *removed = NULL;
    while (item != NULL) {
        if (item->base.value == value) {
            linked_item_t *next = item->next;
            removed = __linklist_remove_item(list, item);
            if (removed != item) {
                error(CODE_INVALID_STATE, "%s: removed item %p does not match expected item %p", debug_name_get(&list->base), removed, item);
            }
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

    if_try(__linklist_insert_item_after(list, list->tail, item)) {
        debug("%s: enqueued item %p with value %p", debug_name_get(&list->base), item, value);
    }

    return _os_code;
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
    debug("%s: dequeued item %p with value %p", debug_name_get(&list->base), item, value);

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

    return try(__linklist_insert_item_before(list, list->head, item));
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
    linked_item_t *item = NULL;

    while (list->head != NULL) {
        item = __linklist_remove_item(list, list->head);

        if (item == NULL) {
            error(CODE_INVALID_STATE, "%s: failed to remove head item", debug_name_get(&list->base));
            break;
        } else {
            try(__linklist_append_empty(list, item));
        }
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

