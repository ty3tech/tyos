#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"


typedef struct __enumerable enumerable_i;
typedef struct __sequence sequence_i;
typedef struct __list list_i;



typedef bool(*linq_predicate_t)(void *value, void *args);


typedef struct __enumerable {
    container_t base;
    code_t (*get_iterator)(enumerable_i *self, iterator_t *itr, iterator_dir_t dir);
} enumerable_i;

typedef struct __sequence {
    code_t (*get_at)(sequence_i *self, len_t index);
    code_t (*insert_at)(sequence_i *self, void *value, len_t index);
    code_t (*remove_at)(sequence_i *self, len_t index);
} sequence_i;

typedef struct __list {
    code_t (*add)(list_i *self, void *value);
    code_t (*remove)(list_i *self, void *value);
    code_t (*clear)(list_i *self);
} list_i;


code_t remove_all(iterator_t *it, linq_predicate_t predicate, void *args);

