#pragma once

#include "common.h"
#include "t3/containers/core.h"





#define LIST_ITEM_FLAG_EMPTY 0x01
#define LIST_ITEM_FLAG_HEAD 0x02
#define LIST_ITEM_FLAG_TAIL 0x04
#define LIST_ITEM_FLAG_CUSTOM 0x08
#define LIST_ITEM_FLAG_MASK (~(LIST_ITEM_FLAG_EMPTY | LIST_ITEM_FLAG_HEAD | LIST_ITEM_FLAG_TAIL))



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
    // container_size_tr count;
} linked_list_t;



void linked_list_init(linked_list_t *list, container_size_tr init_item_count, bool auto_expand);
bool linked_list_contains_value(linked_list_t *list, void *value);
container_size_tr linked_list_remove_all(linked_list_t *list, void *value);
code_t linked_list_enqueue(linked_list_t *list, void *value, item_flags_tr flags);
void *linked_list_dequeue(linked_list_t *list, item_flags_tr *out_flags);
code_t linked_list_push(linked_list_t *list, void *value, item_flags_tr flags);
void *linked_list_pop(linked_list_t *list, item_flags_tr *out_flags);

