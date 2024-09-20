#pragma once

#include "common.h"
#include "t3/containers/core.h"



typedef struct {
    container_t base;
    datatype_t datatype;
    container_size_tr count;
} arraylist_t;




arraylist_t *arraylist_create(container_size_tr init_item_count, datatype_t datatype, bool auto_expand);
code_t arraylist_init(arraylist_t *list, datatype_t datatype, container_size_tr init_item_count, bool auto_expand);
bool arraylist_contains_value(arraylist_t *list, void *value);
container_size_tr arraylist_remove_all(arraylist_t *list, void *value);
code_t arraylist_add(arraylist_t *list, void *value);
void *arraylist_remove(arraylist_t *list, container_size_tr index);
void *arraylist_get(arraylist_t *list, container_size_tr index);
index_t arraylist_index_of(arraylist_t *list, void *value);
void arraylist_foreach(arraylist_t *list, void (*callback)(void *value, container_size_tr index, void *args), void *args);
void arraylist_dispose(arraylist_t *list);