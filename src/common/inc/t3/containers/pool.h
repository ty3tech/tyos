#pragma once

#include "t3_common.h"
#include "t3/containers/core.h"


#define POOL_ITEM_FLAG_ALLOCD (CONTAINER_FLAG_CUSTOM << 0)
#define POOL_ITEM_FLAG_MASK (CONTAINER_FLAG_MASK | (~(POOL_ITEM_FLAG_ALLOCD)))


typedef struct {
    container_t base;
} pool_t;


extern void pool_init(pool_t *self, container_size_tr init_size, bool auto_expand);
extern void pool_reset(pool_t *self);
extern void *pool_take(pool_t *self);
extern bool pool_return(pool_t *self, void *value);
