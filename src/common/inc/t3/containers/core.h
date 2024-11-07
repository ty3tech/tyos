#pragma once

#include "t3_common.h"


struct __container;
struct __container_item;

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

#define CONTAINER_FLAG_AUTO_EXPAND 0x01
#define CONTAINER_FLAG_CUSTOM 0x02
#define CONTAINER_FLAG_MASK (~(CONTAINER_FLAG_AUTO_EXPAND))

#define CONTAINER_ITEM_FLAG_RESERVED 0x01
#define CONTAINER_ITEM_FLAG_CUSTOM 0x02
#define CONTAINER_ITEM_FLAG_MASK (~(CONTAINER_ITEM_FLAG_RESERVED))


typedef enum {
    CONTAINER_TYPE_UNKNOWN,
    CONTAINER_TYPE_ARRAY,
    CONTAINER_TYPE_ARRAYLIST,
    CONTAINER_TYPE_LINKLIST,
    CONTAINER_TYPE_STACK,
    CONTAINER_TYPE_QUEUE,
    CONTAINER_TYPE_POOL,
    CONTAINER_TYPE_HASHTABLE,
    CONTAINER_TYPE_CUSTOM
} container_type_t;


typedef struct __iterator {
    void *current;
    void *container;
    void *__state;
    void *(*next)(struct __iterator *self);
} iterator_t;


// TODO: lowest level container that can be reused and expanded in other container types?
typedef struct __container {
    debug_name();
    id16_t id;
    container_flags_tr flags;
    container_size_tr capacity;
    struct __container_item *items;
    mlen_t item_size;
    const allocator_t *mem;
    idgen_t idgen;
} container_t;

// TODO: lowest level list item that can be reused and expanded in other list types?
typedef struct __container_item {
    id16_t id;
    void *value;
    item_flags_tr flags;
    struct __container *container; // TODO: necessary?
} container_item_t;

typedef struct {
    container_type_t type;
    mlen_t item_size;
    bool auto_expand;
} container_create_args_t;

extern void container_init(container_t *self, container_type_t type, mlen_t item_size, bool auto_expand);
extern bool container_is_initialized(container_t *self);
extern void container_item_init(container_item_t *item, void *container, void *value);
extern void container_item_reset(container_item_t *item);
extern code_t container_expand(container_t *self, container_size_tr add_capacity);
extern code_t container_resize(container_t *self, container_size_tr new_capacity);
extern void container_dispose(container_t *self);


extern bool iterator_next(iterator_t *self);
extern void *iterator_end(iterator_t *self);


#define typed_container_def(_name, _type) \
typedef struct __##_name##_container { \
    debug_name(); \
    container_flags_tr flags; \
    container_size_tr capacity; \
    struct __##_name##_container_item *items; \
    mlen_t item_size; \
    const allocator_t *mem; \
} _name##_container_t; \
typedef struct __##_name##container_item { \
    _type *value; \
    item_flags_tr flags; \
    struct __$$_name##_container *container; \
} _name##_container_item_t; 


