#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"
#include "t3/containers/linklist.h"


typedef struct {
    linklist_t base;
    container_size_tr count;
} queue_t;

typedef struct {
    debug_name()
    container_size_tr init_capacity;
    bool auto_expand;
    const allocator_t *mem;
#if OS_CAPS(CORE_LOG)
    component_log_t *log;
    log_config_t *log_config;
#endif
} queue_config_t;

#define QUEUE_CONFIG_DEFAULT \
    debug_name_init_empty() \
    .init_capacity = 0, \
    .auto_expand = true, \
    .mem = ALLOCATOR_DEFAULT \
    CONTAINER_LOG_CONFIG_DEFAULT
#define QUEUE_CONFIG(...) CONFIG(queue_config_t, QUEUE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


extern code_t queue_init(queue_t *self, queue_config_t *args);
extern code_t queue_enqueue(queue_t *self, void *value);
extern void *queue_dequeue(queue_t *self);
extern void *queue_peek(queue_t *self);
extern void queue_clear(queue_t *self);
extern void queue_dispose(queue_t *self);



#define typed_queue_def(_name, _type) \
code_t _name##_queue_init(queue_t *self, queue_config_t *args); \
code_t _name##_queue_enqueue(queue_t *self, _type##_t *value); \
_type##_t *_name##_queue_dequeue(queue_t *self); \
_type##_t *_name##_queue_peek(queue_t *self); \
void _name##_queue_clear(queue_t *self); \
void _name##_queue_dispose(queue_t *self); \


#define typed_queue_impl(_name, _type) \
code_t _name##_queue_init(queue_t *self, queue_config_t *args) { \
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


