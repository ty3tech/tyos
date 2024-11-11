#pragma once

#include "t3_common.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/queue.h"
#include "t3/containers/pool.h"


#if OS_CAPS(CORE_EVENTS)


struct __event_t;

// TODO: remove return value from event callback
// TODO: rename to event_handler_t, callback should be for function pointers
typedef void *(*event_callback_t)(struct __event_t *event, void *sender, void *args, void *state);

// TODO: add event subscription state
typedef struct {
    event_callback_t callback;
    void *state;
} event_subscription_t;

typedef struct __event_t {
    debug_name();
    len_t subscriber_count;
    event_subscription_t *subscriptions;
    void(*on_emit_result)(void *result);
    struct __event_t *chain_event;
    event_callback_t chain_handler;
} event_t;

typedef struct __event_manager {
    hashtable_t events;
    unsigned int count;
    bool auto_create;
    void *impl;
} event_manager_t;



extern event_t *event_create();
extern event_t *event_init(event_t *self);
extern code_t event_subscribe(event_t *event, event_callback_t callback, void *state);
extern bool event_unsubscribe(event_t *event, event_callback_t callback);
extern void event_emit(event_t *event, void *sender, void *args);
extern void event_dispose(event_t **event);


extern void event_manager_init(event_manager_t *self, hashtable_key_type_t key_type);
extern len_t event_manager_event_count(event_manager_t *self);
extern len_t event_manager_subscriber_count(event_manager_t *self, void *event_id);
extern event_t *event_manager_add_event(event_manager_t *self, void *id);
extern code_t event_manager_subscribe(event_manager_t *self, void *id, event_callback_t callback, void *state);
extern bool event_manager_unsubscribe(event_manager_t *self, void *id, event_callback_t callback);
extern void event_manager_emit(event_manager_t *self, void *id, void *sender, void *args);
extern void event_manager_dispose(event_manager_t *self);


typedef struct __queued_event {
    event_t *event;
    void *sender;
    void *args;
    void *state;
    event_callback_t dispose_callback;
} queued_event_t;

typed_queue_def(event, queued_event);
typed_pool_def(event, queued_event);

extern void queued_event_dispose_args(queued_event_t *qe);


#endif