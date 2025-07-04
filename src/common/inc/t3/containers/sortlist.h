#pragma once


#include "t3/containers/linklist.h"

// TODO: implement list that automatically sorts items based on a key/datatype
// i.e. when an item is added, it's inserted in the correct position
// and when an item is removed, the list is re-sorted
// can be used for things like os_timed_functions, etc.



typedef struct {
    linklist_t base;
    container_size_tr count;
    container_item_type_t item_type;
    datatype_compare_t compare;
    bool allow_duplicates;
    bool auto_sort;
    sort_dir_t sort_dir;
    bool is_sorted;
} sortlist_t;

typedef struct {
    debug_name()
    container_size_tr init_capacity;
    bool auto_expand;
    const allocator_t *mem;
    container_item_type_t item_type;
    impl_t impl;
    datatype_compare_t compare;
    bool allow_duplicates;
    bool auto_sort;
    sort_dir_t sort_dir;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} sortlist_config_t;

#define SORTLIST_CONFIG_DEFAULT \
    debug_name_init_empty() \
    .init_capacity = 0, \
    .auto_expand = true, \
    .mem = ALLOCATOR_DEFAULT, \
    .item_type = {DATATYPE_PTR, sizeof(ptr_t)}, \
    .impl = NULL, \
    .compare = NULL, \
    .allow_duplicates = true, \
    .auto_sort = false, \
    .sort_dir = SORT_DIR_ASCENDING \
    CONTAINER_LOG_CONFIG_DEFAULT
#define SORTLIST_CONFIG(...) CONFIG(sortlist_config_t, SORTLIST_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

extern sortlist_t *sortlist_create(sortlist_config_t *args);
extern code_t sortlist_init(sortlist_t *self, sortlist_config_t *args);
extern code_t sortlist_sort(sortlist_t *self);
extern code_t sortlist_get_at(sortlist_t *self, index_t index, void **value);
extern void *sortlist_peek_head(sortlist_t *self);
extern void *sortlist_peek_tail(sortlist_t *self);
extern void *sortlist_dequeue(sortlist_t *self);
extern void *sortlist_pop(sortlist_t *self);
extern code_t sortlist_add(sortlist_t *self, void *value);
extern code_t sortlist_remove(sortlist_t *self, void *value);
extern code_t sortlist_remove_at(sortlist_t *self, index_t index);
extern code_t sortlist_remove_all(sortlist_t *self, void *value);
extern container_size_t sortlist_clear(sortlist_t *self);
extern void sortlist_dispose(sortlist_t *self);

