#pragma once

#include "t3_common.h"
#include "t3/math.h"
#include "t3/hal/core.h"


typedef enum {
    SEARCH_COMBINE_DEFAULT = 0,
    SEARCH_COMBINE_AND = 1,
    SEARCH_COMBINE_OR = 2,
} search_combine_t;

// TODO: implement in containers
typedef struct __enumerator {
    void *current;
    bool (*move_next)(struct __enumerator *self);
    void *impl;
} enumerator_t;



#define DEF_SEARCH_COMBINE SEARCH_COMBINE_AND



__decl_initializer__(atomic_ops);



void idgen_init(idgen_t *self, id32_t start_id);
id32_t idgen_next(idgen_t *self);
id32_t idgen_peek(idgen_t *self);
uint64_t idgen_checksum(idgen_t *self);



// void panic(code_t code, const char *msg, ...);
// void panicv(code_t code, const char_t *msg, va_list valist);
