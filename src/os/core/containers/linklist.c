#include "t3/containers/linklist.h"
#include "t3/core.h"
#include "t3/core/mem.h"


#define LINKED_ITEM_SIZE sizeof(linked_item_t)
#define MIN_LINKLIST_CAPACITY 4
#ifndef LINKLIST_VALIDATE_BEFORE
#define LINKLIST_VALIDATE_BEFORE 0
#endif
#ifndef LINKLIST_VALIDATE_AFTER
#define LINKLIST_VALIDATE_AFTER 0
#endif
#define LINKLIST_LOG_COUNT 0

static code_t __validate_list_state(linklist_t *self, int retry_count, bool list_in_transition);
static bool __is_item_empty(linklist_t *self, linked_item_t *item);
static linked_item_t *__find_start(linklist_t *self, linked_item_t *end_item);
static linked_item_t *__find_end(linklist_t *self, linked_item_t *start_item);
static code_t __linklist_append_empty(linklist_t *self, linked_item_t *item, bool suppress_validation);
static linked_item_t *__linklist_remove_item(linklist_t *self, linked_item_t *item);



static iterator_dir_t __linklist_itr_dir(linklist_t *self, iterator_dir_t dir) {
    if (self->base.container_type == CONTAINER_TYPE_STACK) {
        // stacks work in reverse order as the most recent item is added to the tail of the list
        // so reverse the direction for stack iterators
        if (dir == ITERATOR_DIR_FORWARD) {
            return ITERATOR_DIR_REVERSE;
        } else if (dir == ITERATOR_DIR_REVERSE) {
            return ITERATOR_DIR_FORWARD;
        }
    } else {
        return dir;
    }
}

mindex_t linklist_get_item_index(linklist_t *self, linked_item_t *item, iterator_dir_t dir) {
    iterator_dir_t actual_dir = __linklist_itr_dir(self, dir);

    if (actual_dir == ITERATOR_DIR_FORWARD) {
        mindex_t index = 0;
        linked_item_t *search = self->head;

        while (search != NULL && index < self->count) {
            if (search == item) {
                return index;
            }
            search = search->next;
            index++;
        }
    } else if (actual_dir == ITERATOR_DIR_REVERSE) {
        mindex_t index = self->count - 1;
        linked_item_t *search = self->tail;
        
        while (search != NULL && index >= 0) {
            if (search == item) {
                return index;
            }
            search = search->prev;
            index--;
        }
    }

    return INDEX_NOT_FOUND;
}

mindex_t linklist_get_index(linklist_t *self, ptr_t value, iterator_dir_t dir) {
    iterator_dir_t actual_dir = __linklist_itr_dir(self, dir);

    if (actual_dir == ITERATOR_DIR_FORWARD) {
        mindex_t index = 0;
        linked_item_t *search = self->head;

        while (search != NULL && index < self->count) {
            if (search->base.value == value) {
                return index;
            }
            search = search->next;
            index++;
        }
    } else if (actual_dir == ITERATOR_DIR_REVERSE) {
        mindex_t index = self->count - 1;
        linked_item_t *search = self->tail;
        
        while (search != NULL && index >= 0) {
            if (search->base.value == value) {
                return index;
            }
            search = search->prev;
            index--;
        }
    }

    return INDEX_NOT_FOUND;
}

static void *__linklist_iterator_next(iterator_t *itr) {
    // Loop til we've hit end of entries array.
    linklist_t *self = itr->container;
    linked_item_t *item = (linked_item_t *)itr->state;
    iterator_dir_t actual_dir = __linklist_itr_dir(self, itr->dir);

    if (item == NULL) {
        if (actual_dir == ITERATOR_DIR_FORWARD && self->head != NULL) {
            if (itr->item_type == ITERATOR_ITEM_TYPE_INACTIVE) {
                itr->state = self->tail;
            } else {
                itr->state = self->head;
            }
        } else if (actual_dir == ITERATOR_DIR_REVERSE && self->tail != NULL) {
            if (itr->item_type == ITERATOR_ITEM_TYPE_ACTIVE) {
                itr->state = self->tail;
            } else {
                // find end of list starting from tail
                itr->state = __find_end(self, self->tail);
            }
        } else if (actual_dir == ITERATOR_DIR_REVERSE && self->head != NULL) {
            // if we are looking in reverse and the tail is NULL, then if HEAD is not NULL,
            // it means it is a single item list, so we set the state to head
            if (itr->item_type == ITERATOR_ITEM_TYPE_ACTIVE) {
                itr->state = self->head;
            }
        }
    } else {
        if (actual_dir == ITERATOR_DIR_FORWARD) {
            if (item == self->tail && itr->item_type == ITERATOR_ITEM_TYPE_ACTIVE) {
                itr->state = NULL;
            } else {
                itr->state = item->next;
            }
        } else if (actual_dir == ITERATOR_DIR_REVERSE) {
            if (item == self->tail && itr->item_type == ITERATOR_ITEM_TYPE_INACTIVE) {
                itr->state = NULL;
            } else if (item == self->head) {
                itr->state = NULL;
            } else {
                itr->state = item->prev;
            }
        }
    }

    if (itr->state != NULL) { 
        if (itr->target == ITERATOR_TARGET_CONTAINER_ITEM) {
            return itr->state;
        } else if (itr->target == ITERATOR_TARGET_ITEM_INDEX) {
            return (ptr_t)linklist_get_item_index(self, (linked_item_t *)itr->state, itr->dir);
        } else if (itr->target == ITERATOR_TARGET_ITEM_VALUE) {
            return ((linked_item_t *)itr->state)->base.value;
        }
        return ((linked_item_t *)itr->state)->base.value;
    } else {
        return iterator_end(itr);
    }
}

static code_t __linklist_get_iterator(container_t *container, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir) {
    linklist_t *self = container->impl;
    iterator_init(itr, self, __linklist_iterator_next, target, item_type, dir);
    iterator_dir_t actual_dir = __linklist_itr_dir(self, dir);

    // if (actual_dir == ITERATOR_DIR_FORWARD) {
    //     itr->state = self->head;
    // } else if (actual_dir == ITERATOR_DIR_REVERSE) {
    //     itr->state = self->tail;
    // } else {
    //     return error(CODE_INVALID_ARGS, "unsupported iterator direction %d", dir);
    // }
    return CODE_SUCCESS;
}

static code_t __linklist_container_remove_item(container_t *container, void *item) {
    linklist_t *self = container->impl;
    if (container->container_type == CONTAINER_TYPE_STACK) {
        return linklist_remove_last(self, item);
    } else {
        return linklist_remove_first(self, item);
    }
}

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

static linked_item_t *__find_link_from_start(linklist_t *self, linked_item_t *search_item, linked_item_t *start_item) {
    linked_item_t *search = start_item;
    while (search != NULL) {
        if (search->next == search_item) {
            return search;
        }
        search = search->next;
    }

    if (search == NULL) {
        container_error(CODE_INVALID_STATE, "%s - failed to find next link to %p starting from item %p", 
            __func__, search_item, start_item);

    }
    return search;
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
        container_error(CODE_INVALID_STATE, "%s - failed to find end of self starting from item %p", 
            __func__, start_item);

    }
    return search;
}

static linked_item_t *__find_link_from_end(linklist_t *self, linked_item_t *search_item, linked_item_t *end_item) {
    linked_item_t *search = end_item;
    while (search != NULL) {
        if (search->prev == search_item) {
            return search;
        }
        
        search = search->prev;
    }

    if (search == NULL) {
        container_error(CODE_INVALID_STATE, "%s - failed to find prev link to %p starting from item %p", 
            __func__, search_item, end_item);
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
        container_error(CODE_INVALID_STATE, "%s - failed to find start of self starting from item %p", 
            __func__, end_item);

    }
    return search;
}

static void __change_list_count(linklist_t *self, int change) {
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
}

static bool __is_item_empty(linklist_t *self, linked_item_t *item) {
    // search for the item in the empty self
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

// removes an item from it's position in the list, fixes connections between neighboring items,
// updates the list count, and returns the item that was removed. 
// this function does not free the item or it's value, nor does it reassign the item to the empty list. 
// it is the caller's responsibility to do so. after removing the item, it is effectively in a "limbo" state,
// where it is no longer part of the list, but also not part of the empty list, so it can easily be lost if not
// properly handled by the caller.
// if the item is not found, returns NULL.
static linked_item_t *__linklist_remove_item(linklist_t *self, linked_item_t *item) {
#if LINKLIST_VALIDATE_BEFORE
    code_t result = __validate_list_state(self, 0, false);
    if (!SUCCESS) {
        return NULL;
    }
#else
    code_t result = CODE_SUCCESS;
#endif

    if (!SUCCESS) {
        return NULL;
    }

    if (item == NULL || (self->head == NULL && self->tail == NULL)) {
        return NULL;
    }
    
    if (self->head == item && self->tail == NULL) {
        // if the head set and tail is NULL, this is the only item in the self
        self->head = NULL;
        set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
    } else if (self->head == item) {
        self->head = item->next;
        if (self->head == NULL) {
            // if the head has no next item, it shouldn't be removed
            // this indicates that there are no items in the self
            // or the self is in an invalid state...
            container_error(CODE_INVALID_STATE, "head item has no next item but tail != NULL");
            // remove/reassign the head to try and recover?...
            self->head = self->tail;
            set_flags(self->head->base.flags, LIST_ITEM_FLAG_TAIL, false);
            set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
            self->tail = NULL;
            self->head->next = NULL;
            self->head->prev = NULL;
        } else {
            // head->prev should already be NULL...
            self->head->prev = NULL;
            set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
            if (self->head == self->tail) {
                // there were only 2 items (head and tail) and we just removed the head, so 
                // the tail should now be promoted to the head.
                set_flags(self->head->base.flags, LIST_ITEM_FLAG_TAIL, false);
                self->head->next = NULL;
                self->tail = NULL;
            }
        }
        set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
    } else if (self->tail == item) {
        // removing the tail.. check various states and edge cases
        if (item->prev == NULL) {
            // TODO: revisit this state... i think this logic is old...

            // if the tail has no previous item, we shouldn't be removing it
            // this indicates that there are no items in the self
            // or the self is in an invalid state...
            container_error(CODE_INVALID_STATE, "tail has no prev item");
            // remove/reassign the tail to try and recover...
            linked_item_t *tail_prev = __find_link_from_start(self, self->tail, self->head);
            if (tail_prev != NULL && tail_prev != self->head) {
                self->tail = tail_prev;
                self->tail->next = NULL;
                set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            } else {
                self->tail = NULL;
            }
        } else {
            if (item->prev == self->head) {
                // head and tail are only items, remove tail completely
                self->tail = NULL;
                self->head->next = NULL;
            } else {
                self->tail->prev->next = NULL;
                self->tail = item->prev;
                set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            }
        }
        set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
    } else {
        // if the item is not the head or tail, it must be in the middle of the self
        // stitch together any items before and after the item to remove it
        if (item->prev != NULL) {
            item->prev->next = item->next;
        }
        if (item->next != NULL) {
            item->next->prev = item->prev;
        }
    }

    item->next = NULL;
    item->prev = NULL;

    __change_list_count(self, -1);

#if LINKLIST_VALIDATE_AFTER
    // list is still in transition, removed item hasn't been added back to the empty list yet
    __validate_list_state(self, 0, true);
#endif

    return item;
}

static code_t __linklist_append_empty(linklist_t *self, linked_item_t *item, bool suppress_validation) {
    // once removed the item should not retain it's previous place
    code_t result = CODE_SUCCESS;
#if LINKLIST_VALIDATE_BEFORE
    if (!suppress_validation) {
        code_t result = __validate_list_state(self, 0, true);
        if (!SUCCESS) {
            return result;
        }
    }
#endif

    __linked_item_reset(item);

    set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
    set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, true);

    if (self->empty == NULL) {
        self->empty = item;
    } else {
        linked_item_t *end = __find_end(self, self->empty);

        if (end != NULL) {
            end->next = item;
        } else {
            self->empty->next = item;
            result = container_error(CODE_INVALID_STATE, "failed to find end of empty self");
        }
    }

#if LINKLIST_VALIDATE_AFTER
    if (!suppress_validation) {
        return __validate_list_state(self, 0, false);
    }
#else
    return result;
#endif
}

static void __update_item_ptr(linked_item_t **item, ptr_t prev_items, ptr_t new_items) {
    if (*item != NULL) {
        size_t offset = ((size_t)*item) - (size_t)prev_items;
        *item = (linked_item_t *)((ptr_t)new_items + offset);
    }
}

static code_t __validate_item_ptrs(linklist_t *self, container_item_t *prev_items, const char *stage) {
    for (len_t i = 0; i < self->base.capacity; i++) {
        container_item_t *new_item = &self->base.blocks.items[i];
        container_item_t *prev_item = &prev_items[i];

        if (new_item->id != prev_item->id) {
            container_error(CODE_INVALID_STATE, "item id mismatch %s update_ptrs at index %d: new id %d, prev id %d", 
                stage, i, new_item->id, prev_item->id);
            return CODE_INVALID_STATE;
        }
    }

    return CODE_SUCCESS;
}

static code_t __linklist_expand(linklist_t *self, container_size_tr add_size) {
    container_size_tr prev_size = self->base.capacity;
    // if we're not configured to expand blocks, we need to capture the previous items array
    // so we can update the pointers to the items in the new array after the expand
    // this is because the items array is reallocated and the pointers to the items in the
    // old array will be invalidated if the new array is allocated in a different location
    // if we are configured to expand blocks, we don't need to do this because the items
    // array is not reallocated, it is just expanded in place and the pointers to the
    // items in the array remain valid.
    container_item_t *prev_items = has_flags(self->base.flags, CONTAINER_FLAG_BLOCK_EXPAND) ? NULL : self->base.blocks.items;
    code_t result = container_expand(&self->base, add_size);

    if (FAILURE) {
        return container_error(result, "failed to expand linklist '%s'");
    }

    // TODO: when a container expands, it reallocs the items array which has the chance of
    // allocating a new array in a different location if there is not enough space after the 
    // current alloc. this means that any pointers to the items in the old array will be invalidated
    // and we need to either re-establish the pointers, or maybe store the item index instead of a
    // pointer to the item itself. this is a problem for all containers, not just linklists.
    if (!has_flags(self->base.flags, CONTAINER_FLAG_BLOCK_EXPAND)) {
        if (prev_items != NULL && self->base.blocks.items != prev_items) {
            __validate_item_ptrs(self, prev_items, "BEFORE");

            __update_item_ptr(&self->head, prev_items, self->base.blocks.items);
            __update_item_ptr(&self->tail, prev_items, self->base.blocks.items);

            if (self->head != NULL) {
                linked_item_t *item = self->head;
                while (item != NULL) {
                    __update_item_ptr(&item->next, prev_items, self->base.blocks.items);
                    __update_item_ptr(&item->prev, prev_items, self->base.blocks.items);
                    item = item->next;
                }
            }

            if (self->empty != NULL) {
                container_warn("linklist_expand: empty item list is not NULL, updating pointers. this should only happen if an expand is manually called before the list is full.");
                __update_item_ptr(&self->empty, prev_items, self->base.blocks.items);

                linked_item_t *item = self->empty;
                while (item != NULL) {
                    __update_item_ptr(&item->next, prev_items, self->base.blocks.items);
                    item = item->next;
                }
            }

            __validate_item_ptrs(self, prev_items, "AFTER");
        }
    }

    if (self->empty != NULL) {
        warn("linklist_expand: empty item list is not NULL, this should only happen if an expand is manually called before the list is full.");
    }

    for (slen_t i = prev_size; i < self->base.capacity; i++) {
        linked_item_t *item = (linked_item_t *)container_get_item(&self->base, i);
        // linked_item_t *item = (linked_item_t *)(self->base.items + (i * LINKED_ITEM_SIZE));

        try(__linklist_append_empty(self, item, true));
    }

#if LINKLIST_VALIDATE_BEFORE || LINKLIST_VALIDATE_AFTER
    result = __validate_list_state(self, 0, false);
    if (!SUCCESS) {
        container_error(result, "failed to validate list state after expanding");
    }
#endif

    return result;
}

// finds the first empty item in the self, removes it from where it is in the self, and returns it
// the item must be added back to the self after it is used or it will will be lost (to the linklist)
static linked_item_t *__find_empty_item(linklist_t *self) {
#if LINKLIST_VALIDATE_BEFORE
    code_t result = __validate_list_state(self, 0, false);
    if (!SUCCESS) {
        return NULL;
    }
#endif

    if (self->empty == NULL) {
        if (has_flags(self->base.flags, CONTAINER_FLAG_AUTO_EXPAND)) {
            __linklist_expand(self, self->base.capacity > 0 ? self->base.capacity : MIN_LINKLIST_CAPACITY);
        } else {
            container_error(CODE_NO_DATA, "no empty items available");
            return NULL;
        }
    }
    
    linked_item_t *item = self->empty;
    self->empty = item->next;
    item->next = NULL;
    item->prev = NULL;
    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, false);

#if LINKLIST_VALIDATE_AFTER
    __validate_list_state(self, 0, true);
#endif
    
    return item;
}

static void __prepend_head(linklist_t *self, linked_item_t *new_item) {
    // insert new_item at the head of the self
    if (new_item == NULL) {
        container_warn("__prepend_head: new item is NULL", new_item);
    } else if (new_item == self->head) {
        // if the new item is already the tail, do nothing
        container_warn("__prepend_head: new item %p is already the head", new_item);
    } else if (self->head == NULL) {
        // first item being added
        self->head = new_item;
    } else if (self->tail == NULL) {
        // only 1 item in self, head. move head to tail and link them
        set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, false);
        set_flags(self->head->base.flags, LIST_ITEM_FLAG_TAIL, true);
        self->tail = self->head;
        self->tail->prev = new_item;
        new_item->next = self->tail;
        self->head = new_item;
    } else if (self->head == self->tail) {
        // this should no longer happen now that empties are stored separately
        container_error(CODE_INVALID_STATE, "__prepend_head: head and tail are the same item");
        set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, false);
        set_flags(self->head->base.flags, LIST_ITEM_FLAG_TAIL, true);
        new_item->next = self->head;
        self->head->prev = new_item;
        self->head = new_item;
    } else {
        if (self->head->next == NULL) {
            // only 2 items in self, should have been caught by the above case
            container_error(CODE_INVALID_STATE, "head has no next item but tail != NULL");
            if (self->tail != NULL) {
                // if there's already a tail, preserve it and add the head just before it?
                // or should head become the tail?
                // this should never happen...
                if (self->tail->prev == NULL) {
                    // if there's no prev for the tail, set the head as the prev
                    container_error(CODE_INVALID_STATE, "tail has no prev but head != tail");
                    self->head->prev = new_item;
                } else {
                    self->head->prev = self->tail->prev;
                }
                self->tail->prev = self->head;
                self->head->next = self->tail;
            } else {
                // if there's no tail, set the tail to the head and set the head to the new item
                self->tail = self->head;
                set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            }
            set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, false);
            new_item->next = self->head;
            self->head = new_item;
        } else {
            // normal case - simply shuffle everything forward and reassign head
            set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, false);
            new_item->next = self->head;
            self->head->prev = new_item;
            self->head = new_item;
        }
    }
    self->head->prev = NULL;
    set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
    __change_list_count(self, 1);
}

static void __append_tail(linklist_t *self, linked_item_t *new_item) {
    // append item at end of self
    if (new_item == NULL) {
        container_warn("__append_tail: new item is NULL", new_item);
    } else if (new_item == self->tail) {
        // if the new item is already the tail, do nothing
        container_warn("__append_tail: new item %p is already the tail", new_item);
    } else if (self->head == NULL) {
        // if there's no head, there's no tail, so set new_item as head instead
        // (which will also set it as the tail)
        __prepend_head(self, new_item);
    } else {
        if (self->tail == NULL) {
            // only 1 item in self, head. add tail and link them
            self->tail = new_item;
            self->tail->prev = self->head;
            self->head->next = self->tail;
        } else {
            // normal case - append new_item to the end of the self
            set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, false);
            new_item->prev = self->tail;
            self->tail->next = new_item;
            self->tail = new_item;
        }

        self->tail->next = NULL;
        set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
        __change_list_count(self, 1);
    }
}

#define MAX_VALIDATE_RETRIES 3

static code_t __validate_list_state(linklist_t *self, int retry_count, bool list_in_transition) {
    if (retry_count >= MAX_VALIDATE_RETRIES) {
        return container_error(CODE_INVALID_STATE, "failed to validate self state after " STR(MAX_VALIDATE_RETRIES) " tries");
    } else if (retry_count > 0) {
        container_debug("retrying self state validation after %d tries", retry_count);
    }

    bool retry = false;
    code_t result = CODE_SUCCESS;

    if (self->head == NULL && self->tail == NULL) {
        // empty self, nothing to validate
        if (self->count != 0) {
            container_error(CODE_INVALID_STATE, "item count %d does not match expected count 0", self->count);
            __change_list_count(self, -self->count);
            return __validate_list_state(self, ++retry_count, list_in_transition);
        }
    } else if (self->head == NULL && self->tail != NULL) {
        // there shouldn't be a tail if there's no head
        container_error(CODE_INVALID_STATE, "head is NULL but tail is not");
        if (__is_item_empty(self, self->tail)) {
            self->tail = NULL;
        } else {
            // if the tail is not in the empty self, we should promote it to the head
            self->head = __find_start(self, self->tail);
            if (self->head == NULL) {
                self->head = self->tail;
                set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
                set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            }
        }
        return __validate_list_state(self, ++retry_count, list_in_transition);
    } else if (self->head == self->tail) {
            // should never reach a case where tail is NULL and head is not...
            container_error(CODE_INVALID_STATE, "head and tail are equal %p", self->head);
            set_flags(self->head->base.flags, LIST_ITEM_FLAG_TAIL, false);
            self->tail = __find_end(self, self->head);
            if (self->tail == self->head) {
                self->tail = NULL;
            } else {
                self->tail->next = NULL;
                set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            }
            // try again after attempting to fix the self
            return __validate_list_state(self, ++retry_count, list_in_transition);
    } else if (self->tail != NULL && self->tail->next != NULL) {
        container_error(CODE_INVALID_STATE, "tail has a next of %p, and should never have a next", self->tail->next);
        if (__is_item_empty(self, self->tail->next)) {
            // it it's in the empty list, just remove the ref
            self->tail->next = NULL;
        } else {
            // otherwise add it to the empty list
            linked_item_t *removed = self->tail->next;
            self->tail->next = NULL;
            if_not_try(__linklist_append_empty(self, removed, true)) {
                // ok, if that failed for some reason try promoting it to tail?
                // linked_item_t *head_end = __find_end(self, self->head);
                // linked_item_t *tail_start = __find_start(self, self->tail);
                // linked_item_t *tail_end = __find_end(self, self->tail);

                // // connect the head and tail together if they are not already
                // if (head_end == NULL || tail_start == NULL) {
                //     container_error(CODE_INVALID_STATE, "failed to find head_end %p or tail_start %p", head_end, tail_start);
                // } else if (tail_start != self->head) {
                //     container_error(CODE_INVALID_STATE, "tail_start %p is not equal to head %p", tail_start, self->head);
                //     if (head_end == tail_end) {
                //         head_end->next = tail_start;
                //         tail_start->prev = head_;
                //     } else {
                //         head_end->next = tail_start;
                //         tail_start->prev = head_end;
                //     }
                // } else if (head_end != self->tail->next) {
                //     container_error(CODE_INVALID_STATE, "head_end %p is not equal to head %p", tail_start, self->head);
                //     if (tail_start == self->head) {
                //         head_end->next = self->tail;
                //         self->tail->prev = head_end;
                //     } else {
                //         head_end->next = tail_start;
                //         tail_start->prev = head_end;
                //     }
                // } else if (head_end->next != tail_start->prev) {
                    
                // }
                
                // if (head_end != NULL) {
                //     head_end->next = tail_start ? tail_start : self->tail;
                // }
                // if (tail_start != NULL) {
                //     tail_start->prev = head_end ? head_end : self->head;
                // }

                if (self->tail->prev == NULL) {
                    linked_item_t *head_end = __find_end(self, self->head);
                    if (head_end == self->tail) {
                        head_end = __find_link_from_start(self, self->tail, self->head);
                        if (head_end == NULL) {
                            self->tail->prev = self->head;
                        }
                    } else {
                        self->tail->prev = head_end;
                    }
                }

                self->tail->next = removed;
                container_error(CODE_INVALID_STATE, "failed to remove tail->next %p, could not add to empty list", self->tail->next);
                removed->prev = self->tail;
                self->tail = removed;
                self->count++;
            }
        }
        return __validate_list_state(self, ++retry_count, list_in_transition);
    } else if (self->head != NULL && self->tail == NULL) {
        // cases where we have only 1 item
        // only 1 item in self
        if (self->head->next != NULL) {
            container_error(CODE_INVALID_STATE, "head has next item but tail == NULL");
            // what to do here, remove the next item? or connect it to tail?
            // if we remove the next item it may be lost...
            // if we connect it to tail, it may be duplicated...
            // check empty self and see if it exists there?
            if (__is_item_empty(self, self->head->next)) {
                self->head->next = NULL;
            } else {
                // if the next item is not in the empty self, it's probably in the self
                // and we should connect it to the tail
                self->head->next->next = __find_start(self, self->tail);
                if (self->head->next->next == NULL) {
                    self->head->next->next = self->tail;
                }
            }
            return __validate_list_state(self, ++retry_count, list_in_transition);
        } else {
            // so far valid 1 item state, check if it's marked as head and tail and count agrees
            bool retry = false;
            if (!has_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD)) {
                container_error(CODE_INVALID_STATE, "item %p is marked as head but is not the head", self->head);
                set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
                retry = true;
            }
            if (self->count != 1) {
                container_error(CODE_INVALID_STATE, "item count %d does not match expected count 1", self->count);
                __change_list_count(self,  -(self->count - 1));
                retry = true;
            }

            if (retry) {
                return __validate_list_state(self, ++retry_count, list_in_transition);
            }
        }
    } else if (self->head != NULL && self->tail != NULL) {
        // all other cases where we have at least 2 items (head and tail are not NULL)
        if (self->head->next == NULL) {
            // either there's only 1 item in self, but previous case should have caught this,
            // or the self is in an invalid state...
            container_error(CODE_INVALID_STATE, "head has no next item but head != tail");
            if (self->tail != NULL) {
                // if there's already a tail, preserve it and add the head just
                if (self->tail->prev != NULL) {
                    self->head->next = self->tail->prev;
                } else {
                    self->head->next = self->tail;
                }
            } else {
                // if there's no tail, set head as tail and retry the insert
                self->tail = self->head;
            }
            // try again after attempting to fix the self
            return __validate_list_state(self, ++retry_count, list_in_transition);
        } else if (self->tail->prev == NULL) {
            // same as above, seems the self is in a bad state...
            container_error(CODE_INVALID_STATE, "tail has no prev item but head != tail");
            self->tail->prev = __find_end(self, self->head);
            if (self->tail->prev == NULL) {
                // if we don't find the end, set the head as the prev, meaning 1 item in self
                self->tail->prev = self->head;
            }
            // try again after attempting to fix the self
            return __validate_list_state(self, ++retry_count, list_in_transition);
        } else if (!has_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD)) {
            container_error(CODE_INVALID_STATE, "head is not marked as head");
            set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
            return __validate_list_state(self, ++retry_count, list_in_transition);
        } else if (!has_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL)) {
            container_error(CODE_INVALID_STATE, "tail is not marked as tail");
            set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, true);
            return __validate_list_state(self, ++retry_count, list_in_transition);
        } else {
            container_size_t item_count = 2; // head and tail
            container_size_t empty_count = 0;
            linked_item_t *item = self->head->next;
            linked_item_t *prev = self->head;
            
            while (item != NULL && item != self->tail) {
                result = ptr_verify(item, MEM_LOC_RAM, NULL);
                if (FAILURE) {
                    container_error(result, "item %p is not valid", item);
                    continue;
                }
                result = ptr_verify(item->prev, MEM_LOC_RAM, NULL);
                if (FAILURE) {
                    container_error(result, "item->prev %p->%p is not valid", item, item->prev);
                    item->prev = prev;
                    retry = true;
                }
                result = ptr_verify(item->next, MEM_LOC_RAM, NULL);
                if (FAILURE) {
                    container_error(result, "item->next %p->%p is not valid", item, item->next);
                }

                if (has_flags(item->base.flags, LIST_ITEM_FLAG_HEAD)) {
                    container_error(CODE_INVALID_STATE, "item %p is marked as head but is not the head", item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
                    retry = true;
                }
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_TAIL)) {
                    container_error(CODE_INVALID_STATE, "item %p is marked as tail but is not the tail", item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
                    retry = true;
                }
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY)) {
                    container_error(CODE_INVALID_STATE, "item %p is marked as empty but is not in the empty self", item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, false);
                    retry = true;
                }
                item = item->next;
                item_count++;
            }

            item = self->empty;
            while (item != NULL) {
                result = ptr_verify(item, MEM_LOC_RAM, NULL);
                if (FAILURE) {
                    container_error(result, "item %p is not valid", item);
                    continue;
                }

                if (has_flags(item->base.flags, LIST_ITEM_FLAG_HEAD)) {
                    container_error(CODE_INVALID_STATE, "empty item %p is marked as head but is not the head", item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_HEAD, false);
                    retry = true;
                }
                if (has_flags(item->base.flags, LIST_ITEM_FLAG_TAIL)) {
                    container_error(CODE_INVALID_STATE, "empty item %p is marked as tail but is not the tail", item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
                    retry = true;
                }
                if (!has_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY)) {
                    container_error(CODE_INVALID_STATE, "empty item %p is not marked as empty", item);
                    set_flags(item->base.flags, LIST_ITEM_FLAG_EMPTY, true);
                    retry = true;
                }
                if (item == self->empty && item->prev != NULL) {
                    container_error(CODE_INVALID_STATE, "first empty item %p has a prev item %p", item, item->prev);
                    item->prev = NULL;
                    retry = true;
                }
                item = item->next;
                empty_count++;
            }

            if (!list_in_transition) {
                container_size_t total_count = item_count + empty_count;
                if (total_count != self->base.capacity) {
                    container_error(CODE_INVALID_STATE, "item_count %d + empty_count %d does not match capacity %d", item_count, empty_count, self->base.capacity);
                    // TODO: fix by searching through base container items and finding the missing items?
                    // retry = true;
                }
            }
        }
    } else {
        // reached an unexpected or unknown state...
        container_error(CODE_INVALID_STATE, "unexpected state, head %p, tail %p", self->head, self->tail);
    }

    // list_in_transition is used to indicate that the list is in a state of transition and items may
    // be missing or in the process of being added/removed, so we want to skip the below validation
    if (!list_in_transition) {
        iterator_t itr;
        result = container_get_iterator(&self->base, &itr, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_ITEM_TYPE_ALL, ITERATOR_DIR_FORWARD);
        if (FAILURE) {
            container_error(result, "failed to get iterator for self");
            return result;
        }

        uint64_t calculated_checksum = 0;
        linked_item_t *item = NULL;
        bool ids[self->base.capacity];
        self->base.mem->set(ids, 0, sizeof(ids));

        // roll through the items in the self and check for any inconsistencies including:
        // - iterator is working
        // - head and tail only have next and prev respectively
        // - all other items have next and prev
        // - all items are linked to another valid item ptr
        // - all item id's are unique and contiguous
        while (iterator_next(&itr)) {
            item = (linked_item_t *)itr.current;

            result = ptr_verify(item, MEM_LOC_RAM, NULL);
            if (FAILURE) {
                container_error(result, "item %p is not valid", item);
                continue;
            }

            if (item->next == item) {
                container_error(CODE_INVALID_STATE, "item %p has next item %p which is itself, creating a circular dependency", item, item->next);
                item->next = NULL;
                retry = true;
            }
            if (item->prev == item) {
                container_error(CODE_INVALID_STATE, "item %p has prev item %p which is itself, creating a circular dependency", item, item->prev);
                item->prev = NULL;
                retry = true;
            }

            if (item == self->head) {
                // these checks may have already been done above, but just in case...
                if (item->prev != NULL) {
                    container_error(CODE_INVALID_STATE, "head item %p has a prev item %p", item, item->prev);
                    item->prev = NULL;
                    retry = true;
                }
                if (item->next == NULL && (self->tail != NULL || self->count != 1)) {
                    container_error(CODE_INVALID_STATE, "head item %p has no next item but tail != NULL or count %d is greater than 1", item, self->count);
                    item->next = self->tail;
                    retry = true;
                }
            } else if (item == self->tail) {
                if (item->next != NULL) {
                    container_error(CODE_INVALID_STATE, "tail item %p has a next item %p", item, item->next);
                    item->next = NULL;
                    retry = true;
                }
                if (item->prev == NULL) {
                    container_error(CODE_INVALID_STATE, "tail item %p has no prev item", item);
                    linked_item_t *prev = __find_end(self, self->head);
                    if (prev != NULL && prev != item) {
                        item->prev = prev;
                        retry = true;
                    } else {
                        container_error(CODE_INVALID_STATE, "tail item %p has no prev item and unable to find tyhe end of the list from the head", item);
                    }
                }
            } else {
                // not head or tail, all other items should have both next and prev
                if (item->next == NULL) {
                    container_error(CODE_INVALID_STATE, "item %p has no next item", item);
                    linked_item_t *next = __find_link_from_end(self, item, self->tail);
                    if (next != NULL && next != item) {
                        item->next = next;
                        retry = true;
                    } else {
                        container_error(CODE_INVALID_STATE, "item %p has no next item and unable to find the end of the list from the tail", item);
                    }
                } 
                if (item->prev == NULL) {
                    linked_item_t *prev = __find_link_from_start(self, item, self->head);
                    if (prev != NULL && prev != item) {
                        item->prev = prev;
                        retry = true;
                    } else {
                        container_error(CODE_INVALID_STATE, "item %p has no prev item and unable to find the start of the list from the head", item);
                    }
                }
            }

            if (item->base.id > idgen_peek(&self->base.idgen)) {
                container_error(CODE_INVALID_STATE, "item %p id %d is greater than the current idgen %d. list may be corrupt.", item, item->base.id, idgen_peek(&self->base.idgen));
            } else if (item->base.id == 0) {
                container_error(CODE_INVALID_STATE, "item %p id is 0. list may be corrupt.", item);
            } else {
                calculated_checksum += item->base.id;
                if (ids[item->base.id - 1]) {
                    container_error(CODE_INVALID_STATE, "item %p id %d is not unique. list may be corrupt.", item, item->base.id);
                } else {
                    ids[item->base.id - 1] = true;
                }
            }
        }

        item = self->empty;
        while (item != NULL) {
            if (item->base.id > idgen_peek(&self->base.idgen)) {
                container_error(CODE_INVALID_STATE, "item %p id %d is greater than the current idgen %d. list may be corrupt.", item, item->base.id, idgen_peek(&self->base.idgen));
            } else if (item->base.id == 0) {
                container_error(CODE_INVALID_STATE, "item %p id is 0. list may be corrupt.", item);
            } else {
                calculated_checksum += item->base.id;
                if (ids[item->base.id - 1]) {
                    container_error(CODE_INVALID_STATE, "item %p id %d is not unique. list may be corrupt.", item, item->base.id);
                } else {
                    ids[item->base.id - 1] = true;
                }
            }
            
            item = item->next;
        }

        uint64_t actual_checksum = idgen_checksum(&self->base.idgen);

        if (calculated_checksum != actual_checksum) {
            container_error(CODE_INVALID_STATE, "id checksum %lu does not match idgen checksum %lu. list may be corrupt.", calculated_checksum, actual_checksum);
        }

        for (int i = 0; i < self->base.capacity; i++) {
            if (!ids[i]) {
                container_error(CODE_INVALID_STATE, "id %d is not in the list. list may be corrupt.", i);
            }
        }
    }

    if (retry) {
        return __validate_list_state(self, ++retry_count, list_in_transition);
    }
    
    return CODE_SUCCESS;
}

static code_t __linklist_insert_item_after(linklist_t *self, linked_item_t *after_item, linked_item_t *new_item) {
#if LINKLIST_VALIDATE_BEFORE
    code_t result = __validate_list_state(self, 0, true);
    if (!SUCCESS) {
        return result;
    }
#else
    code_t result = CODE_SUCCESS;
#endif

    if (!SUCCESS) {
        return result;
    }

    if (self->head == NULL) {
        // empty self, add new_item as the head
        __prepend_head(self, new_item);
    } else if (self->tail == NULL || after_item == NULL || after_item == self->tail) {
        // only 1 item in self
        __append_tail(self, new_item);
    } else {
        new_item->prev = after_item;
        new_item->next = after_item->next;
        after_item->next = new_item;

        if (new_item->next != NULL) {
            new_item->next->prev = new_item;
        }
        
        __change_list_count(self, 1);
    }

#if LINKLIST_VALIDATE_AFTER
    return __validate_list_state(self, 0, false);
#else
    return result;
#endif
}

static code_t __linklist_insert_item_before(linklist_t *self, linked_item_t *before_item, linked_item_t *new_item) {
#if LINKLIST_VALIDATE_BEFORE
    code_t result = __validate_list_state(self, 0, true);
    if (!SUCCESS) {
        return result;
    }
#else
    code_t result = CODE_SUCCESS;
#endif

    if (!SUCCESS) {
        return result;
    }

    if (self->head == NULL || before_item == NULL || before_item == self->head) {
        // empty self, add new_item as the head
        __prepend_head(self, new_item);
    } else {
        new_item->next = before_item;
        new_item->prev = before_item->prev;
        before_item->prev = new_item;
        
        if (new_item->prev != NULL) {
            new_item->prev->next = new_item;
        }

        __change_list_count(self, 1);
    }

#if LINKLIST_VALIDATE_AFTER
    return __validate_list_state(self, 0, false);
#else
    return result;
#endif
}


linked_item_t *linklist_insert_before_item(linklist_t *self, linked_item_t *before_item, void *new_item) {
    linked_item_t *empty = __find_empty_item(self);
    
    if (empty != NULL) {
        empty->base.value = new_item;

        __linklist_insert_item_before(self, before_item, empty);
    }

    return empty;
}

linked_item_t *linklist_insert_after_item(linklist_t *self, linked_item_t *after_item, void *new_item) {
    linked_item_t *empty = __find_empty_item(self);
    
    if (empty != NULL) {
        empty->base.value = new_item;
        
        __linklist_insert_item_after(self, after_item, empty);
    }

    return empty;
}

linked_item_t *linklist_insert_before(linklist_t *self, ptr_t before_value, void *new_item) {
    mindex_t index = linklist_get_index(self, before_value, __linklist_itr_dir(self, ITERATOR_DIR_FORWARD));
    
    if (index < 0) {
        container_error(CODE_NOT_FOUND, "item with value %p not found in the list", before_value);
        return NULL;
    }

    linked_item_t *before_item = linklist_get_item_at(self, index);

    if (before_item == NULL) {
        container_error(CODE_NOT_FOUND, "item with value %p not found in the list at index %d", before_value, index);
        return NULL;
    }
    
    linked_item_t *empty = __find_empty_item(self);
    
    if (empty != NULL) {
        empty->base.value = new_item;

        __linklist_insert_item_before(self, before_item, empty);
    }

    return empty;
}

linked_item_t *linklist_insert_after(linklist_t *self, ptr_t after_value, void *new_item) {
    mindex_t index = linklist_get_index(self, after_value, __linklist_itr_dir(self, ITERATOR_DIR_FORWARD));
    
    if (index < 0) {
        container_error(CODE_NOT_FOUND, "item with value %p not found in the list", after_value);
        return NULL;
    }

    linked_item_t *after_item = linklist_get_item_at(self, index);

    if (after_item == NULL) {
        container_error(CODE_NOT_FOUND, "item with value %p not found in the list at index %d", after_value, index);
        return NULL;
    }
    
    linked_item_t *empty = __find_empty_item(self);
    
    if (empty != NULL) {
        empty->base.value = new_item;
        
        __linklist_insert_item_after(self, after_item, empty);
    }

    return empty;
}

code_t linklist_move_item_before(linklist_t *self, linked_item_t *item, linked_item_t *before_item) {
    validate(self != NULL);
    validate(item != NULL);
    validate(before_item != NULL);

    if (item == before_item) {
        // nothing to do, item is already before itself
        return CODE_NO_CHANGE;
    }

    if (self->count < 2) {
        // if there's only 1 item in self, we can't move it before anything
        container_error(CODE_INVALID_STATE, "cannot move item %p before item %p when self has less than 2 items", item, before_item);
        return CODE_INVALID_STATE;
    }

    linked_item_t *removed = __linklist_remove_item(self, item);

    if (removed == NULL) {
        // if the item was not found in the self, return an error
        container_error(CODE_NOT_FOUND, "item %p not found in the list", item);
        return CODE_NOT_FOUND;
    }

    if (removed != item) {
        // if the removed item is not the same as the item we wanted to move, return an error
        container_error(CODE_INVALID_STATE, "removed item %p is not the same as the item %p we wanted to move", removed, item);
        return CODE_INVALID_STATE;
    }

    // remove item from its current position by linking its prev and next items to their neighbors
    // if (item == self->head) {
    //     if (self->count == 2) {
    //         // should only have head and tail, so tail gets promoted to head
    //         self->head = self->tail;
    //         set_flags(self->head->base.flags, LIST_ITEM_FLAG_HEAD, true);
    //         set_flags(self->tail->base.flags, LIST_ITEM_FLAG_TAIL, false);
    //         self->head->prev = NULL;
    //         self->head->next = NULL;
    //         self->tail = NULL;
    //     } else if (item->next != NULL) {
    //         // if the item is the head, we need to set the next item as the new head
    //         self->head = item->next;
    //         self->head->prev = NULL;
    //     } else {
    //         // if the item is the head and has no next, we need to set the tail as the new head
    //         return error(CODE_INVALID_STATE, "item %p is the head but has no next item, and list count is %d, this should not happen", item, self->count);
    //     }
    // } else if (item == self->tail) {
    //     if (self->count == 2) {
    //         // should only have head and tail, so tail simply gets removed
    //         self->tail = NULL;
    //         set_flags(item->base.flags, LIST_ITEM_FLAG_TAIL, false);
    //     } else if (item->prev != NULL) {
    //         // if the item is the tail, we need to set the previous item as the new tail
    //         self->tail = item->prev;
    //         self->tail->next = NULL;
    //     } else {
    //         // if the item is the tail and has no prev, we need to set the head as the new tail
    //         return error(CODE_INVALID_STATE, "item %p is the tail but has no prev item, and list count is %d, this should not happen", item, self->count);
    //     }
    // } else {
    //     if (item->prev != NULL) {
    //         item->prev->next = item->next;
    //     }
    //     if (item->next != NULL) {
    //         item->next->prev = item->prev;
    //     }
    // }

    return __linklist_insert_item_before(self, before_item, item);
}

code_t linklist_move_item_after(linklist_t *self, linked_item_t *item, linked_item_t *after_item) {
    validate(self != NULL);
    validate(item != NULL);
    validate(after_item != NULL);

    if (item == after_item) {
        // nothing to do, item is already after itself
        return CODE_NO_CHANGE;
    }

    if (self->count < 2) {
        // if there's only 1 item in self, we can't move it before anything
        container_error(CODE_INVALID_STATE, "cannot move item %p after item %p when self has less than 2 items", item, after_item);
        return CODE_INVALID_STATE;
    }

    linked_item_t *removed = __linklist_remove_item(self, item);

    if (removed == NULL) {
        // if the item was not found in the self, return an error
        container_error(CODE_NOT_FOUND, "item %p not found in the list", item);
        return CODE_NOT_FOUND;
    }

    if (removed != item) {
        // if the removed item is not the same as the item we wanted to move, return an error
        container_error(CODE_INVALID_STATE, "removed item %p is not the same as the item %p we wanted to move", removed, item);
        return CODE_INVALID_STATE;
    }

    return __linklist_insert_item_after(self, after_item, item);
}

linklist_t *linklist_create(linklist_config_t *config) {
    if (config == NULL) {
        config = &LINKLIST_CONFIG();
    }
    if (config->mem == NULL) {
        config->mem = mem;
    }
    linklist_t *self = config->mem->alloc0(sizeof(linklist_t));
    if (self != NULL) {
        linklist_init(self, config);
    }
    return self;
}

code_t linklist_init(linklist_t *self, linklist_config_t *config) {
    if (config == NULL) {
        config = &LINKLIST_CONFIG();
    }
    container_config_t base_config = CONTAINER_CONFIG();
    base_config.mem = config->mem;
#ifdef DEBUG
    MEMCCPY_FROM(config->mem, &base_config.debug_name, config->debug_name, 0, sizeof(debug_name_t));
#endif
    base_config.auto_expand = config->auto_expand;
    base_config.container_type = config->type;
    base_config.item_size = LINKED_ITEM_SIZE;
    base_config.item_type.datatype = DATATYPE_OBJECT;
    base_config.item_type.size_hint = sizeof(linked_item_t);
    base_config.impl = self;
    base_config.get_iterator = __linklist_get_iterator;
    base_config.remove_item = __linklist_container_remove_item;
#if OS_CAPS(CORE_LOG)
    base_config.log = config->log;
    base_config.log_config = config->log_config;
#endif

    if (config->init_capacity < MIN_LINKLIST_CAPACITY) {
        config->init_capacity = MIN_LINKLIST_CAPACITY;
    }

    container_init(&self->base, &base_config);
    self->head = NULL;
    self->tail = NULL;
    self->empty = NULL;
    self->count = 0;
    self->impl = config->impl;

    if (config->init_capacity > 0) {
        __linklist_expand(self, config->init_capacity);
    }

    return CODE_SUCCESS;
}

bool linklist_contains(linklist_t *self, void *value) {
    linked_item_t *item = self->head;
    while (item != NULL) {
        if (item->base.value == value) {
            return true;
        }
        item = item->next;
    }
    return false;
}

static container_size_tr __linklist_remove(linklist_t *self, void *value, iterator_dir_t search_dir, bool remove_all) {
    slen_t count = 0;
    linked_item_t *item = search_dir == ITERATOR_DIR_FORWARD ? self->head : self->tail;
    linked_item_t *removed = NULL;
    while (item != NULL) {
        linked_item_t *next = search_dir == ITERATOR_DIR_FORWARD ? item->next : item->prev;
        if (item->base.value == value) {
            removed = __linklist_remove_item(self, item);
            if (removed != item) {
                container_error(CODE_INVALID_STATE, "removed item %p does not match expected item %p", removed, item);
            }
            try(__linklist_append_empty(self, item, false));
            count++;

            if (remove_all) {
                item = next;
            } else {
                return count;
            }
        } else {
            item = next;
        }
    }
    return count;
}

code_t linklist_remove_first(linklist_t *self, void *value) {
    container_size_tr removed = __linklist_remove(self, value, ITERATOR_DIR_FORWARD, false);
    if (removed > 0) {
        return CODE_SUCCESS;
    } else {
        return CODE_NOT_FOUND;
    }
}

code_t linklist_remove_last(linklist_t *self, void *value) {
    container_size_tr removed = __linklist_remove(self, value, ITERATOR_DIR_REVERSE, false);
    if (removed > 0) {
        return CODE_SUCCESS;
    } else {
        return CODE_NOT_FOUND;
    }
}

container_size_tr linklist_remove_all(linklist_t *self, void *value) {
    return __linklist_remove(self, value, ITERATOR_DIR_FORWARD, true);
}

code_t linklist_remove_item(linklist_t *self, linked_item_t *item) {
    validate(self != NULL);
    validate(item != NULL);

    linked_item_t *removed = __linklist_remove_item(self, item);
    if (removed != item) {
        container_error(CODE_INVALID_STATE, "removed item %p does not match expected item %p", removed, item);
        return CODE_INVALID_STATE;
    }

    try(__linklist_append_empty(self, item, false));

    return CODE_SUCCESS;
}

static void __linked_item_set_user_flags(linked_item_t *item, item_flags_tr flags) {
    // TODO: validate flags are valid?
    item->base.flags |= (flags & LIST_ITEM_FLAG_MASK);
}

void *linklist_get_head(linklist_t *list) {
    if (list->head == NULL) {
        return NULL;
    }
    return list->head->base.value;
}

void *linklist_get_tail(linklist_t *list) {
    if (list->tail == NULL) {
        if (list->head != NULL) {
            // if the tail is NULL but the head is not, we only have 1 item but it should be considered the tail as well
            return list->head->base.value;
        }
        return NULL;
    }
    return list->tail->base.value;
}

// enqueues an item to the end of the self ensuring that the order is preserved chronologically
code_t linklist_enqueue(linklist_t *self, void *value, item_flags_tr flags) {
    linked_item_t *item = __find_empty_item(self);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->base.value = value;
    __linked_item_set_user_flags(item, flags);

    if_try(__linklist_insert_item_after(self, self->tail, item)) {
        container_debug("enqueued item %p with value %p", item, value);
    }

    return _os_code;
}

void *linklist_dequeue(linklist_t *self, item_flags_tr *out_flags) {
    if (self->head == NULL) {
        return NULL;
    }

    linked_item_t *item = __linklist_remove_item(self, self->head);
    
    if (item == NULL) {
        container_error(CODE_INVALID_STATE, "failed to remove head item");
        return NULL;
    } 

    void *value = item->base.value;
    if (out_flags != NULL) {
        *out_flags = item->base.flags;
    }
    container_debug("dequeued item %p with value %p", item, value);

    try(__linklist_append_empty(self, item, false));

    return value;
}

// pushes an item to the front of the stack ensuring that the last item pushed is the next item popped
code_t linklist_push(linklist_t *self, void *value, item_flags_tr flags) {
    linked_item_t *item = __find_empty_item(self);

    if (item == NULL) {
        return CODE_ALLOC_FAIL;
    }

    item->base.value = value;
    __linked_item_set_user_flags(item, flags);

    return try(__linklist_insert_item_after(self, self->tail, item));
}

void *linklist_pop(linklist_t *self, item_flags_tr *out_flags) {
    if (self->head == NULL) {
        return NULL;
    }

    linked_item_t *item = NULL;

    if (self->tail != NULL) {
        item = __linklist_remove_item(self, self->tail);
    } else if (self->head != NULL) {
        item = __linklist_remove_item(self, self->head);
    } else {
        if (self->count > 0) {
            // if the count is greater than 0, we should have a tail
            container_error(CODE_INVALID_STATE, "head and tail are NULL but count > 0");
            item = self->head;
        } else {
            // empty self, nothing to pop
            return NULL;
        }
    }

    if (item == NULL) {
        container_error(CODE_INVALID_STATE, "failed to remove tail item");
        return NULL;
    } 

    void *value = item->base.value;
    if (out_flags != NULL) {
        *out_flags = item->base.flags;
    }
    try(__linklist_append_empty(self, item, false));

    return value;
}

void *linklist_peek_head(linklist_t *list) {
    if (list->head == NULL) {
        return NULL;
    }
    return list->head->base.value;
}

void *linklist_peek_tail(linklist_t *list) {
    if (list->tail == NULL) {
        if (list->head != NULL) {
            // if the tail is NULL but the head is not, we only have 1 item but it should be considered the tail as well
            return list->head->base.value;
        }
        return NULL;
    }
    return list->tail->base.value;
}

linked_item_t *linklist_get_item_at(linklist_t *list, index_t index) {
    if (index >= 0) {
        linked_item_t *item = list->head;
        for (index_t i = 0; i < index && item != NULL; i++) {
            item = item->next;
        }
        return item;
    } else {
        linked_item_t *item = list->tail;
        for (index_t i = -1; i > index && item != NULL; i--) {
            item = item->prev;
        }
        return item;
    }
}

ptr_t linklist_get_at(linklist_t *list, index_t index) {
    linked_item_t *item = linklist_get_item_at(list, index);
    if (item != NULL) {
        return item->base.value;
    }
    return NULL;
}

container_size_tr linklist_clear(linklist_t *self) {
    container_size_tr count = 0;
    linked_item_t *item = NULL;

    while (self->head != NULL) {
        item = __linklist_remove_item(self, self->head);

        if (item == NULL) {
            container_error(CODE_INVALID_STATE, "failed to remove head item");
            break;
        } else {
            try(__linklist_append_empty(self, item, false));
        }
        count++;
    }
    
    return count;
}


void linklist_dispose(linklist_t *self) {
    container_dispose(&self->base);

    // linked_item_t *item = self->head;
    // while (item!= NULL) {
    //     // TODO: linked_item_dispose? base_item_dispose?
    //     linked_item_t *next = item->next;
    //     mem->free(item);
    //     item = next;
    // }

    // TODO: need to make it a rule or not that objects don't dispose themselves, only child resources
    // self->base.mem->free(self);
}

