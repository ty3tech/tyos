#pragma once

#include "t3_common.h"
#include "t3/containers/hashtable.h"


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

#endif