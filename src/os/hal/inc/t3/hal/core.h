#pragma once

#include "t3/hal/sys.h"


#ifndef NULL
#ifdef __cplusplus
#define NULL    0
#else
#define NULL    ((void *)0)
#endif
#endif

typedef unsigned int len_t;
typedef unsigned char byte_t;
typedef void* impl_t;

typedef struct {
    byte_t *buf;
    len_t size;
} bytes_t;

typedef unsigned char inst_num_t;
typedef unsigned int claims_mask_t;


typedef struct {
    claims_mask_t mask;
    inst_num_t min_allowed;
    inst_num_t max_allowed;
} hw_claim_t;

typedef enum {
    // success codes
    CODE_SUCCESS = 0,
    // non-failure codes
    CODE_NO_DATA = 1,
    CODE_TRUNCATED = 2,
    // failure codes
    CODE_ERROR = -1,
    CODE_NULL_REF = -2,
    CODE_INVALID_TYPE = -3,
    CODE_INAVLID_SIZE = -4,
    CODE_INAVLID_STATE = -5,
    CODE_INAVLID_ACTION = -6,
    CODE_INVALID_PARAM = -7,
    CODE_INAVLID_DATA = -8,
    CODE_INAVLID_DATATYPE = -9,
    CODE_TIMEOUT = -10,
    CODE_OVERFLOW = -11,
    CODE_LOCKED = -20,
    CODE_ALLOC_FAIL = -30,
    CODE_CLAIM_FAIL = -31,
    CODE_INIT_FAIL = -50,
    CODE_RESOURCE_UNAVAILABLE = -51,
    CODE_KEY_NOT_FOUND = -52,
    CODE_KEY_EXISTS = -53,
    CODE_UNIMPLEMENTED = -100,
} code_t;

struct __board;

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


// UTILITIES
#ifndef count_of
#define count_of(a) (sizeof(a)/sizeof((a)[0]))
#endif

typedef jmp_buf jmp_t;
typedef int(*ex_handler_t)(jmp_t jmp);

void nop(void);
extern void hal_nop(void);
// extern int set_error_handler(jmp_buf *buf);
// void raise_error_msg(char *msg, ...);
extern code_t handle_code(code_t code);
extern bool try(code_t code);
extern bool try_catch(ex_handler_t catch, code_t code);

extern void raise_error_type(int err_type);
extern void raise_error_type_msg(int err_type, char *msg, ...);
extern void *talloc(size_t size);
extern void *trealloc(void *obj, size_t size);
extern void tfree(void *obj, size_t size);
extern void *memt3copy(const void *src, size_t src_start, void *dest, size_t dest_start, size_t len);

extern bytes_t *bytes_alloc(size_t len);
void bytes_init(bytes_t *bytes, byte_t *buf, size_t len);
void bytes_write(bytes_t *bytes, size_t insert_at, size_t len, byte_t *buf);
extern code_t bytes_realloc(bytes_t *self, size_t new_len);
extern code_t bytes_grow(bytes_t *self, size_t add_len);
extern code_t bytes_shrink(bytes_t *self, size_t sub_len);
bytes_t *bytes_view(bytes_t *self, size_t start, size_t end);
extern int bytes_free(bytes_t *self);
