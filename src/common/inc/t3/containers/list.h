#pragma once

#include "common.h"
#include "t3/containers/core.h"



#define LIST_ITEM_FLAG_EMPTY (CONTAINER_FLAG_CUSTOM << 0)
#define LIST_ITEM_FLAG_HEAD (CONTAINER_FLAG_CUSTOM << 1)
#define LIST_ITEM_FLAG_TAIL (CONTAINER_FLAG_CUSTOM << 2)
#define LIST_ITEM_FLAG_CUSTOM (CONTAINER_FLAG_CUSTOM << 3)
#define LIST_ITEM_FLAG_MASK (CONTAINER_FLAG_MASK | (~(LIST_ITEM_FLAG_EMPTY | LIST_ITEM_FLAG_HEAD | LIST_ITEM_FLAG_TAIL)))



typedef struct __linked_item {
    container_item_t base; // TODO:
    // void *value;
    // item_flags_t flags;
    struct __linked_item *next;
    struct __linked_item *prev;
    // void *container; // TODO: necessary?
} linked_item_t;

typedef struct {
    container_t base;
    linked_item_t *head;
    linked_item_t *tail;
    // TODO: container_size_tr count;
} linked_list_t;


linked_list_t *linked_list_create(container_size_tr init_item_count, bool auto_expand);
void linked_list_init(linked_list_t *list, container_size_tr init_item_count, bool auto_expand);
bool linked_list_contains_value(linked_list_t *list, void *value);
container_size_tr linked_list_remove_all(linked_list_t *list, void *value);
code_t linked_list_enqueue(linked_list_t *list, void *value, item_flags_tr flags);
void *linked_list_dequeue(linked_list_t *list, item_flags_tr *out_flags);
code_t linked_list_push(linked_list_t *list, void *value, item_flags_tr flags);
void *linked_list_pop(linked_list_t *list, item_flags_tr *out_flags);
linked_item_t *linked_list_insert_before(linked_list_t *list, linked_item_t *before_item, void *new_item);
linked_item_t *linked_list_insert_after(linked_list_t *list, linked_item_t *after_item, void *new_item);
void linked_list_dispose(linked_list_t *list);


