#pragma once

#include "t3_common.h"
#include "t3/math.h"
#include "t3/hal/core.h"


typedef enum {
    SEARCH_COMBINE_DEFAULT = 0,
    SEARCH_COMBINE_AND = 1,
    SEARCH_COMBINE_OR = 2,
} search_combine_t;

// TODO: 
typedef struct __enumerator {
    void *current;
    bool (*move_next)(struct __enumerator *self);
    void *impl;
} enumerator_t;



#define TRACK_ALLOCS 1
#define DEF_SEARCH_COMBINE SEARCH_COMBINE_AND



#define IDGEN_INIT { \
    .__next_id = 1 \
}

#define IDGEN_CREATE(_name) \
static idgen_t __##_name##_ids = IDGEN_INIT

#define IDGEN_NEXT(_name) idgen_next(&__##_name##_ids)

typedef struct {
    id32_t __next_id;
} idgen_t;


__decl_initializer__(allocators);
__decl_initializer__(atomic_ops);
__decl_initializer__(logging);
__decl_initializer__(hal_logging);


void idgen_init(idgen_t *self, id32_t start_id);
id32_t idgen_next(idgen_t *self);

code_t strla(str_t *self, char_t *text, str_len_t len);
str_t strl(char_t *text, str_len_t len);
code_t stra(str_t *self, char_t *text);
str_t str(char_t *text);
len_t strsize(char_t *str);
char_t *strclone(char_t *src);
bool strempty(char_t *str);
void str_dispose(str_t *str);

void __print_allocs_summary();
void mem_update_frame(frame_t frame);
len_t mem_available();
void mem_set_def_allocator(const allocator_t *allocator);

void panic(char *msg, ...);