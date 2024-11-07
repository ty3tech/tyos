#pragma once

#include "t3_common.h"
#include "t3/containers/core.h"

#define POOL_FLAG_PRESERVE (CONTAINER_FLAG_CUSTOM << 0)
#define POOL_FLAG_MASK (CONTAINER_FLAG_MASK | (~(POOL_FLAG_PRESERVE)))


#define POOL_ITEM_FLAG_ALLOCD (CONTAINER_ITEM_FLAG_CUSTOM << 0)
#define POOL_ITEM_FLAG_PRESERVE (CONTAINER_ITEM_FLAG_CUSTOM << 1)
#define POOL_ITEM_FLAG_MASK (CONTAINER_ITEM_FLAG_MASK | (~(POOL_ITEM_FLAG_ALLOCD | POOL_ITEM_FLAG_PRESERVE)))


typedef struct {
    container_t base;
} pool_t;


extern void pool_init(pool_t *self, container_size_tr init_size, bool auto_expand);
extern void pool_reset(pool_t *self);
extern void *pool_take(pool_t *self);
extern bool pool_return(pool_t *self, void *value);
int pool_prealloc_all(pool_t *self, len_t item_size);
int pool_prealloc(pool_t *self, len_t item_size, len_t item_count);



#define typed_pool_def(_name, _type) \
void _name##_pool_init(pool_t *self, container_size_tr init_size, bool auto_expand); \
void _name##_pool_reset(pool_t *self); \
_type##_t *_name##_pool_take(pool_t *self); \
bool _name##_pool_return(pool_t *self, _type##_t *value); \
int _name##_pool_prealloc_all(pool_t *self); \
int _name##_pool_prealloc(pool_t *self, len_t item_count); \


#define typed_pool_impl(_name, _type) \
void _name##_pool_init(pool_t *self, container_size_tr init_size, bool auto_expand) { \
    pool_init(self, init_size, auto_expand); \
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
int _name##_pool_prealloc_all(pool_t *self) { \
    return pool_prealloc_all(self, sizeof(_type##_t)); \
} \
int _name##_pool_prealloc(pool_t *self, len_t item_count) { \
    return pool_prealloc(self, sizeof(_type##_t), item_count); \
} \


#define typed_pool(_name, _type) \
typed_pool_def(_name, _type) \
typed_pool_impl(_name, _type) 

