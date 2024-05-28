#pragma once

#include "t3/hal/core.h"



// TODO: 
typedef struct __enumerator {
    void *current;
    bool (*move_next)(struct __enumerator *self);
    void *impl;
} enumerator_t;

typedef struct {
    id32_t __next_id;
} idgen_t;



void idgen_init(idgen_t *self, id32_t start_id);
id32_t idgen_next(idgen_t *self);

len_t strsize(const char *str);