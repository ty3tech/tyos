#pragma once

#include "t3_common.h"
// #include "t3/hal/sys.h"


typedef id8_t cpu_id_t;


// PROPERTIES
#define prop(Tval, Tobj, name) \
struct { \
    Tval (*get)(Tobj *owner); \
    void (*set)(Tobj *owner, Tval value); \
} name

#define propg(Tval, Tobj, name) \
struct { \
    Tval (*get)(struct Tobj *owner); \
} name


// BOUND FUNCTIONS
typedef struct __bound_func {
    void *owner;
    float (*invoke)(void *owner);
} bound_func_f;

typedef struct __bound_func_i {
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


// UTILITIES
#ifndef count_of
#define count_of(a) (sizeof(a)/sizeof((a)[0]))
#endif


/* yields the current unit of execution to allow the system to schedule other tasks 
and run any queued events */
extern void yield(void);

extern code_t handle_error_code(code_t os_code, int native_code, bool panic_on_err, catch_t catch, 
    void *stack_ptr, const char_t *file, int line, const char_t *function, const char_t *expression);
extern const char_t *hal_code_to_string(int native_code);