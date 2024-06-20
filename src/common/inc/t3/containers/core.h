#pragma once

#include "common.h"


#ifndef item_flags_tr
typedef slen_t item_flags_t;
#define item_flags_tr item_flags_t
#endif

#ifndef container_flags_tr
typedef slen_t container_flags_t;
#define container_flags_tr container_flags_t
#endif

#ifndef container_size_tr
typedef slen_t container_size_t;
#define container_size_tr container_size_t
#endif


// TODO: lowest level list item that can be reused and expanded in other list types?
typedef struct __list_item {
    void *value;
    item_flags_t flags;
    void *container; // TODO: necessary?
} container_item_t;

// TODO: lowest level container that can be reused and expanded in other container types?
typedef struct {
    container_flags_tr flags;
    container_size_tr count;
} container_t;

void container_item_init(container_item_t *item, void *container, void *value);
void container_item_reset(container_item_t *item);
