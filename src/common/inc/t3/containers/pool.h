#pragma once

#include "common.h"
#include "t3/containers/core.h"


#define POOL_ITEM_FLAG_ALLOCD 0x01
#define POOL_ITEM_FLAG_AUTO_EXPAND 0x02


typedef struct {
    container_t base;
    // container_item_t *items;
} pool_t;