#pragma once


#include "t3_common.h"
#include "t3/mem.h"
#include "t3/component.h"
#include "t3/log.h"


#if OS_CAPS(CORE_CONTAINERS)

// if defined, containers will expand using blocks of items instead of a single contiguous block
// this allows for more efficient memory usage when the container is sparsely populated
// but may result in slower access times due to the need to traverse multiple blocks
#define CFG_CONTAINER_BLOCK_EXPAND 1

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
typedef len_t container_size_t;
#define container_size_tr container_size_t
#endif

#ifndef container_index_tr
typedef index_t container_index_t;
#define container_index_tr container_index_t
#endif

// if set, containers will automatically expand when they reach capacity and items are added
// this is the default behavior for some containers, but can be disabled/enabled for specific use cases
#define CONTAINER_FLAG_AUTO_EXPAND 0x01
// if set, this flag indicates the the container items have preallocated values that should be freed
// when the container is disposed or resized. this is useful for containers that are initialized 
// with a set of values that should be reused, such as pools
#define CONTAINER_FLAG_PREALLOC 0x02
// if set, containers will expand using blocks of items instead of a single contiguous block
// this allows for more efficient memory usage when the container is sparsely populated
// but may result in slower access times due to the need to traverse multiple blocks
// without this flag, containers will expand using a single contiguous block of items
#define CONTAINER_FLAG_BLOCK_EXPAND 0x04
// this flag marks the beginning of any custom flags defined by container implementations 
// or user code. it is used to distinguish custom flags from the standard flags defined above
// and should not be used by container implementations or user code directly
// instead, custom flags should be defined in the range 0x08 - 0xFF
#define CONTAINER_FLAG_CUSTOM 0x08
#define CONTAINER_FLAG_MASK (~(CONTAINER_FLAG_AUTO_EXPAND))

#define CONTAINER_ITEM_FLAG_PREALLOCD 0x01
#define CONTAINER_ITEM_FLAG_RESERVED 0x02
#define CONTAINER_ITEM_FLAG_CUSTOM 0x04
#define CONTAINER_ITEM_FLAG_MASK (~(CONTAINER_ITEM_FLAG_RESERVED))

#if OS_CAPS(CORE_LOG)
#define CONTAINER_LOG_CONFIG_DEFAULT , .log_config = NULL, .log = NULL
#else
#define CONTAINER_LOG_CONFIG_DEFAULT
#endif

#ifndef CONTAINER_LOG
#if OS_CAPS(CORE_LOG)
#define CONTAINER_LOG self->base.log
#else
#define CONTAINER_LOG NULL
#endif
#endif

#if OS_CAPS(CORE_LOG)
#define container_debug(_msg, ...) component_debug(CONTAINER_LOG, _msg OPT_VARGS(__VA_ARGS__));
#define container_verbose(_msg, ...) component_verbose(CONTAINER_LOG, _msg OPT_VARGS(__VA_ARGS__));
#define container_info(_msg, ...) component_info(CONTAINER_LOG, _msg OPT_VARGS(__VA_ARGS__));
#define container_warn(_msg, ...) component_warn(CONTAINER_LOG, _msg OPT_VARGS(__VA_ARGS__));
#define container_error(_code, _msg, ...) component_error(CONTAINER_LOG, _code, _msg OPT_VARGS(__VA_ARGS__));
#define container_fatal(_code, _msg, ...) component_fatal(CONTAINER_LOG, _code, _msg OPT_VARGS(__VA_ARGS__));
#else
#define container_debug(_msg, ...)
#define container_verbose(_msg, ...)
#define container_info(_msg, ...)
#define container_warn(_msg, ...)
#define container_error(_code, _msg, ...)
#define container_fatal(_code, _msg, ...)
#endif


typedef enum {
    CONTAINER_TYPE_UNKNOWN,
    CONTAINER_TYPE_ARRAY,
    CONTAINER_TYPE_ARRAYLIST,
    CONTAINER_TYPE_LINKLIST,
    CONTAINER_TYPE_SORTLIST,
    CONTAINER_TYPE_STACK,
    CONTAINER_TYPE_QUEUE,
    CONTAINER_TYPE_POOL,
    CONTAINER_TYPE_HASHTABLE,
    CONTAINER_TYPE_CUSTOM
} container_type_t;

typedef enum {
    ITERATOR_DIR_FORWARD,
    ITERATOR_DIR_REVERSE,
} iterator_dir_t;

typedef enum {
    ITERATOR_TARGET_ITEM_VALUE,
    ITERATOR_TARGET_ITEM_INDEX,
    ITERATOR_TARGET_CONTAINER_ITEM,
} iterator_target_t;

typedef enum {
    ITERATOR_ITEM_TYPE_ACTIVE,
    ITERATOR_ITEM_TYPE_INACTIVE,
    ITERATOR_ITEM_TYPE_ALL,
} iterator_item_type_t;

typedef enum {
    SORT_DIR_ASCENDING,
    SORT_DIR_DESCENDING,
} sort_dir_t;

typedef struct __iterator iterator_t;

typedef void *(*iterate_func_t)(iterator_t *self);
typedef bool(*linq_predicate_t)(void *value, void *args);

typedef struct __iterator {
    void *current;
    void *container;
    void *state;
    iterator_dir_t dir;
    iterator_target_t target;
    iterator_item_type_t item_type;
    iterate_func_t next;
} iterator_t;

typedef struct __iterator_config {
    void *container_impl;
    iterate_func_t next;
    iterator_target_t target;
    iterator_item_type_t item_type;
    iterator_dir_t dir;
} iterator_config_t;
#define ITERATOR_CONFIG_DEFAULT \
    .container_impl = NULL, \
    .next = NULL, \
    .target = ITERATOR_TARGET_CONTAINER_ITEM, \
    .item_type = ITERATOR_ITEM_TYPE_ACTIVE, \
    .dir = ITERATOR_DIR_FORWARD
#define ITERATOR_CONFIG(...) CONFIG(iterator_config_t, ITERATOR_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct {
    iterator_t base;
    len_t item_count;
    size_t item_size;
    void *items;
} iterator_simple_t;

typedef struct __container_state container_state_t;
typedef struct __container container_t;
typedef struct __container_item container_item_t;
typedef struct __container_item_block container_item_block_t;

typedef struct {
    datatype_t datatype;
    mlen_t size_hint;
} container_item_type_t;

typedef union {
    // TODO: always assume values will be the same size as capacity?
    void **values;
    bool prealloc;
} container_item_init_t;

// TODO: lowest level list item that can be reused and expanded in other list types?
typedef struct __container_item {
    id16_t id;
    void *value;
    item_flags_tr flags;
    struct __container *container; // TODO: necessary?
} container_item_t;

typedef struct __container_item_block {
    container_item_block_t *prev; // for linked list of blocks
    container_item_block_t *next; // for linked list of blocks
    container_size_t capacity;
    container_item_t *items;
} container_item_block_t;

// TODO: lowest level container that can be reused and expanded in other container types?
typedef struct __container {
    debug_name()
    id16_t id;
    container_flags_tr flags;
    container_size_tr capacity;
    // 0 for no limit (unless limited by other means)
    container_size_tr max_capacity;
    container_type_t container_type;
    // container_item_t *items;
    container_item_block_t blocks;
    container_item_type_t item_type;  
    mlen_t item_size;
    const allocator_t *mem;
    idgen_t idgen;
    container_state_t *state;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
#endif
    code_t (*container_item_init)(container_t *self, container_item_t *item, void *value);
    code_t (*get_iterator)(struct __container *self, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir);
    code_t (*remove_item)(struct __container *self, void *item);
    impl_t impl;
} container_t;

typedef struct {
    debug_name()
    container_item_type_t item_type;
    container_item_init_t item_init;
    container_size_t init_capacity;
    container_size_t max_capacity;
    container_type_t container_type;
    mlen_t item_size;
    bool auto_expand;
    bool block_expand;
    const allocator_t *mem;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
    code_t (*container_item_init)(container_t *self, container_item_t *item, void *value);
    code_t (*get_iterator)(struct __container *self, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir);
    code_t (*remove_item)(container_t *self, void *item);
    impl_t impl;
} container_config_t;

#define CONTAINER_CONFIG_DEFAULT \
    debug_name_init_empty() \
    .item_type = {DATATYPE_UNKNOWN, 0}, \
    .item_init = {0}, \
    .init_capacity = 0, \
    .max_capacity = 0, \
    .container_type = CONTAINER_TYPE_UNKNOWN, \
    .item_size = 0, \
    .auto_expand = false, \
    .block_expand = CFG_CONTAINER_BLOCK_EXPAND, \
    .mem = ALLOCATOR_DEFAULT, \
    .get_iterator = NULL, \
    .remove_item = NULL, \
    .impl = NULL \
    CONTAINER_LOG_CONFIG_DEFAULT
#define CONTAINER_CONFIG(...) CONFIG(container_config_t, CONTAINER_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))







extern code_t container_init(container_t *self, container_config_t *args);
// TODO: hide thee funcions? they should only be used on init?
// int container_init_values(container_t *self, container_item_init_t *item_init);
// int container_prealloc_values(container_t *self, bool overwrite_existing);
// int container_preset_values(container_t *self, void **values, container_size_t value_count, bool overwrite_existing);
extern bool container_is_initialized(container_t *self);
// extern code_t container_item_init(container_item_t *item, void *container, void *value);
extern void container_item_reset(container_item_t *item);
extern code_t container_expand(container_t *self, container_size_tr add_capacity);
extern code_t container_resize(container_t *self, container_size_tr new_capacity);
extern void container_dispose(container_t *self);

extern container_item_t *container_get_item(container_t *self, container_index_t index);
extern void *container_get_value(container_t *self, container_index_t index);
extern code_t container_set_value(container_t *self, container_index_t index, void *value);
extern void *container_find_first_item(container_t *self, void *item);
extern void *container_find_first(container_t *self, iterator_target_t target, iterator_item_type_t item_type, linq_predicate_t predicate, void *args);
extern void *container_find_last_item(container_t *self, void *item);
extern void *container_find_last(container_t *self, iterator_target_t target, iterator_item_type_t item_type, linq_predicate_t predicate, void *args);
// a positive return value indicates the number of items removed, while a negative return value indicates an error code
extern code_t container_remove_all(container_t *self, iterator_target_t target, iterator_item_type_t item_type, linq_predicate_t predicate, void *args);

// TODO: interface/linq functions?...
extern code_t container_get_iterator(container_t *self, iterator_t *itr, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir);
extern code_t container_remove(container_t *self, iterator_target_t target, void *item);
extern code_t container_remove_item(container_t *self, void *item);
extern code_t container_remove_value(container_t *self, void *value);
extern code_t container_remove_at(container_t *self, container_index_t index);

extern code_t iterator_init(iterator_t *self, void *container_impl, iterate_func_t next, iterator_target_t target, iterator_item_type_t item_type, iterator_dir_t dir);
extern code_t iterator_config(iterator_t *self, iterator_config_t *config);
extern void iterator_simple_init(iterator_simple_t *self, void *items, size_t item_size, len_t item_count, iterator_dir_t dir, iterate_func_t next);
extern bool iterator_next(iterator_t *self);
extern void *iterator_end(iterator_t *self);
extern len_t iterator_count(iterator_t *self);
extern len_t iterator_remaining(iterator_t *self);

#define typed_container_def(_name, _type) \
typedef struct __##_name##_container { \
    debug_name() \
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

#endif
