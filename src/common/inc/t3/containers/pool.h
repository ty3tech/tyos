#pragma once

#include "t3_common.h"
#include "t3/containers/core.h"

#define POOL_FLAG_PRESERVE (CONTAINER_FLAG_CUSTOM << 0)
#define POOL_FLAG_MASK (CONTAINER_FLAG_MASK | (~(POOL_FLAG_PRESERVE)))


#define POOL_ITEM_FLAG_ALLOCD (CONTAINER_ITEM_FLAG_CUSTOM << 0)
#define POOL_ITEM_FLAG_PRESERVE (CONTAINER_ITEM_FLAG_CUSTOM << 1)
#define POOL_ITEM_FLAG_PREALLOC (CONTAINER_ITEM_FLAG_CUSTOM << 2)
#define POOL_ITEM_FLAG_MASK (CONTAINER_ITEM_FLAG_MASK | (~(POOL_ITEM_FLAG_ALLOCD | POOL_ITEM_FLAG_PRESERVE)))


typedef struct {
    container_t base;
    // available item count
    container_size_t count;
} pool_t;

typedef struct {
    debug_name()
    container_item_init_t item_init;
    container_item_type_t item_type;
    container_size_tr init_capacity;
    container_size_tr max_capacity;
    bool auto_expand;
    bool preserve_returned_values;
    const allocator_t *mem;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} pool_config_t;

#define POOL_CONFIG_DEFAULT \
    debug_name_init({0}) \
    .item_init = {.prealloc = true}, \
    .item_type = {DATATYPE_UNKNOWN, 0}, \
    .init_capacity = 0, \
    .max_capacity = 0, \
    .auto_expand = true, \
    .preserve_returned_values = true, \
    .mem = ALLOCATOR_DEFAULT \
    CONTAINER_LOG_CONFIG_DEFAULT
#define POOL_CONFIG(...) CONFIG(pool_config_t, POOL_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))
#define TYPED_POOL_CONFIG(_type, ...) POOL_CONFIG(.item_type = {DATATYPE_OBJECT, sizeof(_type)}, __VA_ARGS__)
// #define TYPED_POOL_CONFIG(_type) {{0}, {0}, {DATATYPE_OBJECT, sizeof(_type)}, 0, true, true, mem, NULL};


extern code_t pool_init(pool_t *self, pool_config_t *args);
extern void pool_reset(pool_t *self);
extern void *pool_take(pool_t *self);
extern bool pool_try_return(pool_t *self, void *value);
extern bool pool_return(pool_t *self, void *value);
int pool_prealloc_all(pool_t *self, len_t item_size);
int pool_prealloc(pool_t *self, len_t item_size, len_t item_count); 
bool pool_is_empty(pool_t *self);
bool pool_is_full(pool_t *self);
bool pool_is_item_taken(pool_t *self, void *item);


#define typed_pool_def(_name, _type) \
code_t _name##_pool_init(pool_t *self, pool_config_t *args); \
void _name##_pool_reset(pool_t *self); \
_type##_t *_name##_pool_take(pool_t *self); \
bool _name##_pool_return(pool_t *self, _type##_t *value); \
int _name##_pool_prealloc_all(pool_t *self); \
int _name##_pool_prealloc(pool_t *self, len_t item_count); \
bool _name##_pool_is_empty(pool_t *self); \
bool _name##_pool_is_full(pool_t *self); \
bool _name##_pool_is_item_taken(pool_t *self, void *item);

#define typed_pool_impl(_name, _type) \
code_t _name##_pool_init(pool_t *self, pool_config_t *args) { \
    args->item_type.size_hint = sizeof(_type##_t); \
    args->item_type.datatype = DATATYPE_OBJECT;\
    return pool_init(self, args); \
} \
void _name##_pool_reset(pool_t *self) { \
    pool_reset(self); \
} \
_type##_t *_name##_pool_take(pool_t *self) { \
    return (_type##_t *)pool_take(self); \
} \
bool _name##_pool_return(pool_t *self, _type##_t *value) { \
    return pool_return(self, value); \
} \
bool _name##_pool_try_return(pool_t *self, _type##_t *value) { \
    return pool_try_return(self, value); \
} \
int _name##_pool_prealloc_all(pool_t *self) { \
    return pool_prealloc_all(self, sizeof(_type##_t)); \
} \
int _name##_pool_prealloc(pool_t *self, len_t item_count) { \
    return pool_prealloc(self, sizeof(_type##_t), item_count); \
} \
bool _name##_pool_is_empty(pool_t *self) { \
    return pool_is_empty(self); \
} \
bool _name##_pool_is_full(pool_t *self) { \
    return pool_is_full(self); \
} \
bool _name##_pool_is_item_taken(pool_t *self, void *item) { \
    return pool_is_item_taken(self, item); \
} 

