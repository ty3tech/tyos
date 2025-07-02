#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"


typedef struct {
    linklist_t base;
    container_size_tr count;
} stack_t;

typedef struct {
    debug_name()
    container_size_tr init_capacity;
    bool auto_expand;
    const allocator_t *mem;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} stack_config_t;

#define STACK_CONFIG_DEFAULT \
    debug_name_init_empty() \
    .init_capacity = 0, \
    .auto_expand = true, \
    .mem = ALLOCATOR_DEFAULT \
    CONTAINER_LOG_CONFIG_DEFAULT
#define STACK_CONFIG(...) CONFIG(stack_config_t, STACK_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


extern code_t stack_init(stack_t *self, stack_config_t *args);
extern code_t stack_push(stack_t *self, void *value);
extern void *stack_pop(stack_t *self);
extern void *stack_peek(stack_t *self);
extern void stack_clear(stack_t *self);
extern void stack_dispose(stack_t *self);