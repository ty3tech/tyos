#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"


typedef struct {
    linklist_t base;
    container_size_tr count;
} queue_t;

typedef struct {
    debug_name_t debug_name;
    container_size_tr init_capacity;
    bool auto_expand;
    const allocator_t *mem;
    log_config_t *log_config;
} queue_create_args_t;

#define QUEUE_CREATE_ARGS_DEF() {{0}, 0, true, &mem, NULL}


extern code_t queue_init(queue_t *self, queue_create_args_t *args);
extern code_t queue_enqueue(queue_t *self, void *value);
extern void *queue_dequeue(queue_t *self);
extern void *queue_peek(queue_t *self);
extern void queue_clear(queue_t *self);
extern void queue_dispose(queue_t *self);



#define typed_queue_def(_name, _type) \
code_t _name##_queue_init(queue_t *self, queue_create_args_t *args); \
code_t _name##_queue_enqueue(queue_t *self, _type##_t *value); \
_type##_t *_name##_queue_dequeue(queue_t *self); \
_type##_t *_name##_queue_peek(queue_t *self); \
void _name##_queue_clear(queue_t *self); \
void _name##_queue_dispose(queue_t *self); \


#define typed_queue_impl(_name, _type) \
code_t _name##_queue_init(queue_t *self, queue_create_args_t *args) { \
    return queue_init(self, args); \
} \
code_t _name##_queue_enqueue(queue_t *self, _type##_t *value) { \
    return queue_enqueue(self, value); \
} \
_type##_t *_name##_queue_dequeue(queue_t *self) { \
    return (_type##_t *)queue_dequeue(self); \
} \
_type##_t *_name##_queue_peek(queue_t *self) { \
    return (_type##_t *)queue_peek(self); \
} \
void _name##_queue_clear(queue_t *self) { \
    queue_clear(self); \
} \
void _name##_queue_dispose(queue_t *self) { \
    queue_dispose(self); \
} \


