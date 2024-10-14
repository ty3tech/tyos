#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"


typedef struct {
    linklist_t base;
    container_size_tr count;
} queue_t;


extern code_t queue_init(queue_t *self, datatype_t datatype, container_size_tr init_capacity, bool auto_expand);
extern code_t queue_enqueue(queue_t *self, void *value);
extern void *queue_dequeue(queue_t *self);
extern void *queue_peek(queue_t *self);
extern void queue_clear(queue_t *self);
extern void queue_dispose(queue_t *self);