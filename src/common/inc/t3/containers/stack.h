#pragma once


#include "common.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"


typedef struct {
    linklist_t base;
    container_size_tr count;
} stack_t;


code_t stack_init(stack_t *self, datatype_t datatype, container_size_tr init_capacity, bool auto_expand);
code_t stack_push(stack_t *self, void *value);
void *stack_pop(stack_t *self);
void *stack_peek(stack_t *self);
void stack_clear(stack_t *self);
void stack_dispose(stack_t *self);