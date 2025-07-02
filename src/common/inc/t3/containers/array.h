#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"


#define ARRAY_ITEM_SIZE sizeof(container_item_t)


typedef struct {
    container_t base;
    container_item_type_t item_type;
    len_t count;
} array_t;

typedef struct {
    debug_name()
    container_item_init_t item_init;
    container_item_type_t item_type;
    len_t capacity;
    const allocator_t *mem;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} array_config_t;

#define ARRAY_CONFIG_DEFAULT \
    debug_name_init_empty() \
    .item_init = NULL, \
    .item_type = { .datatype = DATATYPE_UNKNOWN, .size_hint = 0 }, \
    .capacity = 0, \
    .mem = ALLOCATOR_DEFAULT \
    CONTAINER_LOG_CONFIG_DEFAULT
#define ARRAY_CONFIG(...) CONFIG(array_config_t, ARRAY_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


extern array_t *array_alloc(len_t item_size, len_t item_count);
extern array_t *array_create(array_config_t *args);
extern code_t array_init(array_t *self, array_config_t *args);
extern len_t array_get_count(array_t *self);
extern void *array_get(array_t *self, len_t index);
extern bool array_try_get(array_t *self, len_t index, void **out_value);
extern code_t array_set(array_t *self, len_t index, void *value);
extern code_t array_resize(array_t *self, len_t new_count);
extern code_t array_remove_item(array_t *self, void *item);
extern array_t *array_slice(array_t *self, len_t slices[]);
extern index_t array_index_of(array_t *self, void *value);
extern bool array_contains(array_t *self, void *value);
extern void array_foreach(array_t *self, void (*callback)(void *_value, index_t _index, void *_args), void *args);
extern void array_dispose(array_t *self);


#define array_get_type(_type, _array, _index) (_type *)array_get(_array, _index)



#define typed_array_def(_name, _type) \
typedef struct __##_name##_array {\
    array_t base;\
    len_t(*get_count)(struct __##_name##_array *self);\
} _name##_array_t;\
\
_name##_array_t *_name##_array_create(array_config_t *args);\
code_t _name##_array_init(_name##_array_t *self, array_config_t *args);\
len_t _name##_array_get_count(_name##_array_t *self);\
_type##_t *_name##_array_get(_name##_array_t *self, len_t index);\
bool _name##_array_try_get(_name##_array_t *self, len_t index, _type##_t *out_value);\
code_t _name##_array_set(_name##_array_t *self, len_t index, _type##_t *value);\
code_t _name##_array_resize(_name##_array_t *self, len_t new_count);\
array_t *_name##_array_slice(_name##_array_t *self, len_t slices[]);\
index_t _name##_array_index_of(_name##_array_t *self, _type##_t *value);\
bool _name##_array_contains(_name##_array_t *self, _type##_t *value);\
void _name##_array_foreach(_name##_array_t *self, void (*callback)(_type##_t *_value, index_t _index, void *_args), void *args);\
void _name##_array_dispose(_name##_array_t *self);




#define typed_array_impl(_name, _type) \
_name##_array_t *_name##_array_create(array_config_t *args) { \
    if (args->mem == NULL) {\
        args->mem = mem;\
    }\
    _name##_array_t *self = args->mem->alloc(sizeof(_name##_array_t)); \
    if (self == NULL) { \
        error(CODE_ALLOC_FAIL, "failed to allocate array"); \
    } \
    try(_name##_array_init(self, args)); \
    self->get_count = _name##_array_get_count; \
    return self; \
}\
\
code_t _name##_array_init(_name##_array_t *self, array_config_t *args) {\
    return array_init(&self->base, args);\
}\
\
len_t _name##_array_get_count(_name##_array_t *self) {\
    return array_get_count(&self->base);\
}\
\
_type##_t *_name##_array_get(_name##_array_t *self, len_t index) {\
    return (_type##_t *)array_get(&self->base, index);\
}\
\
bool _name##_array_try_get(_name##_array_t *self, len_t index, _type##_t *out_value) {\
    return array_try_get(&self->base, index, (void **)out_value);\
}\
\
code_t _name##_array_set(_name##_array_t *self, len_t index, _type##_t *value) {\
    return array_set(&self->base, index, value);\
}\
\
code_t _name##_array_resize(_name##_array_t *self, len_t new_count) {\
    return array_resize(&self->base, new_count);\
}\
\
array_t *_name##_array_slice(_name##_array_t *self, len_t slices[]) {\
    /* TODO: slice into typed array? */ \
    return array_slice(&self->base, slices);\
}\
\
index_t _name##_array_index_of(_name##_array_t *self, _type##_t *value) {\
    return array_index_of(&self->base, value);\
}\
\
bool _name##_array_contains(_name##_array_t *self, _type##_t *value) {\
    return array_contains(&self->base, value);\
}\
\
void _name##_array_foreach(_name##_array_t *self, void (*callback)(_type##_t *_value, index_t _index, void *_args), void *args) {\
    for (container_size_tr i = 0; i < self->base.count; i++) {\
        callback((_type##_t *)container_get_value(&self->base.base, i), i, args);\
    }\
}\
\
void _name##_array_dispose(_name##_array_t *self) {\
    array_dispose(&self->base);\
}


