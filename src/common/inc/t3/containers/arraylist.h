
#pragma once

#include "t3_common.h"
#include "t3/containers/core.h"



typedef struct {
    container_t base;
    datatype_t datatype;
    container_size_tr count;
} arraylist_t;

typedef struct {
    debug_name()
    container_item_init_t item_init;
    container_item_type_t item_type;
    len_t init_capacity;
    const allocator_t *mem;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} arraylist_config_t;

#define ARRAYLIST_CONFIG_DEFAULT \
    debug_name_init_empty() \
    .item_init = {0}, \
    .item_type = {DATATYPE_UNKNOWN, 0}, \
    .init_capacity = 0, \
    .mem = ALLOCATOR_DEFAULT \
    CONTAINER_LOG_CONFIG_DEFAULT
#define ARRAYLIST_CONFIG(...) CONFIG(arraylist_config_t, ARRAYLIST_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


extern arraylist_t *arraylist_create(arraylist_config_t *args);
extern code_t arraylist_init(arraylist_t *list, arraylist_config_t *args);
extern bool arraylist_contains_value(arraylist_t *list, void *value);
extern container_size_tr arraylist_remove_all(arraylist_t *list, void *value);
extern code_t arraylist_add(arraylist_t *list, void *value);
extern code_t arraylist_remove(arraylist_t *self, void *value);
extern void *arraylist_remove_at(arraylist_t *list, container_size_tr index);
extern len_t arraylist_clear(arraylist_t *self, bool dispose_values);
extern void *arraylist_get(arraylist_t *list, container_size_tr index);
extern index_t arraylist_index_of(arraylist_t *list, void *value);
extern bool arraylist_contains(arraylist_t *self, void *value);
extern void arraylist_foreach(arraylist_t *list, void (*callback)(void *value, index_t index, void *args), void *args);
extern void arraylist_dispose(arraylist_t *list);