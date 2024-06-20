#pragma once

#include "common.h"
#include "t3/containers/core.h"


#define POOL_ITEM_FLAG_ALLOCD 0x01
#define POOL_ITEM_FLAG_AUTO_EXPAND 0x02


typedef struct {
    container_t base;
} pool_t;


void pool_init(pool_t *self, container_size_tr init_size);
void pool_reset(pool_t *self);
void *pool_take(pool_t *self);
bool pool_return(pool_t *self, void *value);
