#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"


typedef struct {
    linklist_t base;
    container_size_tr count;
} stack_t;

typedef struct {
    debug_name_t debug_name;
    container_size_tr init_capacity;
    bool auto_expand;
    const allocator_t *mem;
    log_config_t *log_config;
} stack_create_args_t;

#define STACK_CREATE_ARGS_DEF() {{0}, 0, true, &mem, NULL}


extern code_t stack_init(stack_t *self, stack_create_args_t *args);
extern code_t stack_push(stack_t *self, void *value);
extern void *stack_pop(stack_t *self);
extern void *stack_peek(stack_t *self);
extern void stack_clear(stack_t *self);
extern void stack_dispose(stack_t *self);