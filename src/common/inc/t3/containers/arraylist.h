#pragma once

#include "t3_common.h"
#include "t3/containers/core.h"



typedef struct {
    container_t base;
    datatype_t datatype;
    container_size_tr count;
} arraylist_t;




extern arraylist_t *arraylist_create(datatype_t datatype, container_size_tr init_item_count, bool auto_expand);
extern code_t arraylist_init(arraylist_t *list, datatype_t datatype, container_size_tr init_item_count, bool auto_expand);
extern bool arraylist_contains_value(arraylist_t *list, void *value);
extern container_size_tr arraylist_remove_all(arraylist_t *list, void *value);
extern code_t arraylist_add(arraylist_t *list, void *value);
extern void *arraylist_remove(arraylist_t *list, container_size_tr index);
extern void *arraylist_get(arraylist_t *list, container_size_tr index);
extern index_t arraylist_index_of(arraylist_t *list, void *value);
extern void arraylist_foreach(arraylist_t *list, void (*callback)(void *value, index_t index, void *args), void *args);
extern void arraylist_dispose(arraylist_t *list);