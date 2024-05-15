#pragma once

#include "t3/hal/core.h"


// TODO: 
typedef struct __enumerator {
    void *current;
    bool (*move_next)(struct __enumerator *self);
    void *impl;
} enumerator_t;


/*
// PROPERTIES
#define prop(Tval, Tobj, name) \
struct { \
    Tval (*get)(struct Tobj *owner); \
    void (*set)(struct Tobj *owner, Tval value); \
} name

#define propg(Tval, Tobj, name) \
struct { \
    Tval (*get)(struct Tobj *owner); \
} name


// BOUND FUNCTIONS
typedef struct {
    void *owner;
    float (*invoke)(void *owner);
} bound_func_f;

typedef struct {
    void *owner;
    int32_t (*invoke)(void *owner);
} bound_func_i;

typedef struct {
    void *owner;
    bool (*invoke)(void *owner);
} bound_func_b;

typedef struct {
    void *owner;
    void (*invoke)(void *owner);
} bound_func_v;

typedef struct {
    void *owner;
    void *(*invoke)(void *owner);
} bound_func_p;


// ERROR HANDLING
#define raise_error_msg(msg) \
    printf("[ERROR] " #msg "\n")

#define raise_error_msgf(msg, ...) \
    printf("[ERROR] " #msg "\n", __VA_ARGS__)

*/

// moved to HAL
// int set_error_handler(jmp_buf *buf);
// // void raise_error_msg(char *msg, ...);
// void raise_error_type(int err_type);
// void raise_error_type_msg(int err_type, char *msg, ...);
// void *talloc(size_t size);
// void *trealloc(void *obj, size_t size);
// void *tfree(void *obj, size_t size);
// void *memt3copy(const void *src, size_t src_start, void *dest, size_t dest_start, size_t len);
