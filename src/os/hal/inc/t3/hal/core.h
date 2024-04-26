#pragma once

#include "t3/hal/sys.h"


typedef unsigned char byte_t;
typedef void* impl_t;

typedef struct {
    byte_t *buf;
    size_t len;
} bytes_t;

typedef enum {
    CODE_SUCCESS = 0,
    CODE_ERROR = -1,
    CODE_INVALID_TYPE = -2,
} code_t;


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


// extern int set_error_handler(jmp_buf *buf);
// void raise_error_msg(char *msg, ...);
extern void handle_code(code_t code);
extern void raise_error_type(int err_type);
extern void raise_error_type_msg(int err_type, char *msg, ...);
extern void *talloc(size_t size);
extern void *trealloc(void *obj, size_t size);
extern void tfree(void *obj, size_t size);
extern void *memt3copy(const void *src, size_t src_start, void *dest, size_t dest_start, size_t len);
