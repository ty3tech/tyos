#pragma once


#include "common.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"

// TODO: queue implementation using linklist
typedef struct {
    linklist_t base;
    container_size_tr count;
} queue_t;


void queue_init(queue_t *self, datatype_t datatype, container_size_tr init_capacity, bool auto_expand);
void queue_enqueue(queue_t *self, void *value);
void *queue_dequeue(queue_t *self);
void *queue_peek(queue_t *self);
void queue_clear(queue_t *self);
void queue_dispose(queue_t *self);