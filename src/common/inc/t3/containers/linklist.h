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
    LINKLIST_TYPE_SORTLIST = CONTAINER_TYPE_SORTLIST,
    LINKLIST_TYPE_CUSTOM = CONTAINER_TYPE_CUSTOM
} linklist_type_t;

typedef struct __linked_item {
    container_item_t base; // TODO:
    struct __linked_item *next;
    struct __linked_item *prev;
} linked_item_t; // TODO: should this be renamed to linklist_item_t for clarity?

typedef struct {
    container_t base;
    linked_item_t *head;
    linked_item_t *tail;
    linked_item_t *empty;
    container_size_t count;
    impl_t impl;
    // TODO: container_size_tr count;
} linklist_t;

typedef struct {
    debug_name()
    container_size_tr init_capacity;
    bool auto_expand;
    linklist_type_t type;
    const allocator_t *mem;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
    impl_t impl;
} linklist_config_t;

#define LINKLIST_CONFIG_DEFAULT \
    debug_name_init_empty() \
    .init_capacity = 0, \
    .auto_expand = true, \
    .type = LINKLIST_TYPE_NORMAL, \
    .mem = ALLOCATOR_DEFAULT, \
    .impl = NULL \
    CONTAINER_LOG_CONFIG_DEFAULT
#define LINKLIST_CONFIG(...) CONFIG(linklist_config_t, LINKLIST_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


extern linklist_t *linklist_create(linklist_config_t *args);
extern code_t linklist_init(linklist_t *list, linklist_config_t *args);
extern bool linklist_contains(linklist_t *list, void *value);
extern code_t linklist_remove_first(linklist_t *self, void *value);
extern code_t linklist_remove_last(linklist_t *self, void *value);
extern container_size_tr linklist_remove_all(linklist_t *list, void *value);
extern code_t linklist_remove_item(linklist_t *self, linked_item_t *item);
extern void *linklist_get_head(linklist_t *list);
extern void *linklist_get_tail(linklist_t *list);
extern code_t linklist_enqueue(linklist_t *list, void *value, item_flags_tr flags);
extern void *linklist_dequeue(linklist_t *list, item_flags_tr *out_flags);
extern code_t linklist_push(linklist_t *list, void *value, item_flags_tr flags);
extern void *linklist_pop(linklist_t *list, item_flags_tr *out_flags);
extern void *linklist_peek_head(linklist_t *list);
extern void *linklist_peek_tail(linklist_t *list);
extern linked_item_t *linklist_insert_before_item(linklist_t *list, linked_item_t *before_item, void *new_item);
extern linked_item_t *linklist_insert_after_item(linklist_t *list, linked_item_t *after_item, void *new_item);
extern linked_item_t *linklist_insert_before(linklist_t *list, ptr_t before_value, void *new_item);
extern linked_item_t *linklist_insert_after(linklist_t *list, ptr_t after_value, void *new_item);
extern code_t linklist_move_item_after(linklist_t *self, linked_item_t *item, linked_item_t *after_item);
extern code_t linklist_move_item_before(linklist_t *self, linked_item_t *item, linked_item_t *before_item);
extern ptr_t linklist_get_at(linklist_t *list, index_t index);
extern linked_item_t *linklist_get_item_at(linklist_t *list, index_t index);
extern mindex_t linklist_get_index(linklist_t *self, ptr_t value, iterator_dir_t dir);
extern mindex_t linklist_get_item_index(linklist_t *self, linked_item_t *item, iterator_dir_t dir);
extern container_size_tr linklist_clear(linklist_t *list);
extern void linklist_dispose(linklist_t *list);


