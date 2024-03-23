#pragma once

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "pico.h"
#include "pico/stdlib.h"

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


// ERROR HANDLING
#define raise_error_msg(msg) \
    printf("[ERROR] " #msg "\n")

#define raise_error_msgf(msg, ...) \
    printf("[ERROR] " #msg "\n", __VA_ARGS__)



int set_error_handler(jmp_buf *buf);
// void raise_error_msg(char *msg, ...);
void raise_error_type(int err_type);
void raise_error_type_msg(int err_type, char *msg, ...);
void *talloc(size_t size);
void *trealloc(void *obj, size_t size);
void *tfree(void *obj, size_t size);
void *memt3copy(const void *src, size_t src_start, void *dest, size_t dest_start, size_t len);
