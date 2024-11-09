#pragma once

#include "t3_common.h"
#include "t3/containers/core.h"



#define LIST_ITEM_FLAG_EMPTY (CONTAINER_FLAG_CUSTOM << 0)
#define LIST_ITEM_FLAG_HEAD (CONTAINER_FLAG_CUSTOM << 1)
#define LIST_ITEM_FLAG_TAIL (CONTAINER_FLAG_CUSTOM << 2)
#define LIST_ITEM_FLAG_CUSTOM (CONTAINER_FLAG_CUSTOM << 3)
#define LIST_ITEM_FLAG_MASK (CONTAINER_FLAG_MASK | (~(LIST_ITEM_FLAG_EMPTY | LIST_ITEM_FLAG_HEAD | LIST_ITEM_FLAG_TAIL)))


typedef enum {
    LINKLIST_TYPE_NORMAL = CONTAINER_TYPE_LINKLIST,
    LINKLIST_TYPE_QUEUE = CONTAINER_TYPE_QUEUE,
    LINKLIST_TYPE_STACK = CONTAINER_TYPE_STACK,
    LINKLIST_TYPE_CUSTOM = CONTAINER_TYPE_CUSTOM
} linklist_type_t;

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
} linklist_t;

typedef struct {
    const char *debug_name;
    container_size_tr init_capacity;
    bool auto_expand;
    linklist_type_t type;
    const allocator_t *mem;
} linklist_create_args_t;

#define LINKLIST_CREATE_ARGS_DEF() {NULL, 0, true, LINKLIST_TYPE_NORMAL, &mem}


extern linklist_t *linklist_create(linklist_create_args_t *args);
extern code_t linklist_init(linklist_t *list, linklist_create_args_t *args);
extern bool linklist_contains_value(linklist_t *list, void *value);
extern container_size_tr linklist_remove_all(linklist_t *list, void *value);
extern code_t linklist_enqueue(linklist_t *list, void *value, item_flags_tr flags);
extern void *linklist_dequeue(linklist_t *list, item_flags_tr *out_flags);
extern code_t linklist_push(linklist_t *list, void *value, item_flags_tr flags);
extern void *linklist_pop(linklist_t *list, item_flags_tr *out_flags);
extern linked_item_t *linklist_insert_before(linklist_t *list, linked_item_t *before_item, void *new_item);
extern linked_item_t *linklist_insert_after(linklist_t *list, linked_item_t *after_item, void *new_item);
extern container_size_tr linklist_clear(linklist_t *list);
extern void linklist_dispose(linklist_t *list);


