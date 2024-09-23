#pragma once


#include "common.h"
#include "t3/containers/core.h"


typedef struct {
    container_t base;
    datatype_t datatype;
    len_t count;
} array_t;


code_t array_init(array_t *self, void **init_values, len_t init_count);
void *array_get(array_t *self, len_t index);
bool array_try_get(array_t *self, len_t index, void **out_value);
code_t array_set(array_t *self, len_t index, void *value);
code_t array_resize(array_t *self, len_t new_count);
array_t *array_slice(array_t *self, len_t slices[]);
void array_dispose(array_t *self);