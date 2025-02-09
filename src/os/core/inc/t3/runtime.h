#pragma once


#include "t3/core.h"


#if OS_CAPS(CORE_RUNTIME)


typedef struct {
    // void *impl;
    // TODO: dispose should take a allocator_t ref to free the impl
    void(*dispose)(void *impl);
    // bool was_allocated;
} disposable_t;

#if OS_CAPS(CORE_SERIALIZATION)
typedef struct {
    struct __serialized_fields *(*get_fields)(void *impl);
    void(*on_deserialized)(void *impl);
    // void *impl;
} serializable_t;
#endif


typedef struct __type_info {
    const char *name;
    datatype_t datatype;
    len_t size_hint;
    struct __type_info *member_info;
} type_info_t;

// TODO: reflection-like api?
// TODO: static runtime info for basic types?
typedef struct {
    // void *impl;
    // char *name;
    // datatype_t type;
    len_t type_size;
    len_t(*calc_size)(void *impl);
    void(*reset)(void *impl);
    void*(*clone)(void *obj, bool deep);
    void(*copy)(void *dest, void *src, bool deep);
#if OS_CAPS(CORE_SERIALIZATION)
    serializable_t serializable;
#endif
    disposable_t disposable;
} runtime_info_t;

typedef struct {
    void *impl;
    bool was_allocated; // TODO: rename to is_allocated
    runtime_info_t *runtime;
} runtime_obj_t;


runtime_obj_t *runtime_obj_create(runtime_info_t *runtime, void *impl, bool was_allocated);
void runtime_obj_init(runtime_obj_t *self, runtime_info_t *runtime, void *impl, bool was_allocated);
void runtime_obj_reinit(runtime_obj_t **self, runtime_info_t *runtime, void *impl, bool was_allocated);
bool runtime_obj_dispose(runtime_obj_t *self);

#endif

