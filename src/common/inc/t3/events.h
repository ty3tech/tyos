#pragma once

#include "t3_common.h"
#include "t3/containers/arraylist.h"
#include "t3/containers/hashtable.h"


#if OS_CAPS(CORE_EVENTS)


struct __event_t;

// TODO: remove return value from event callback?
typedef void (*event_handler_t)(struct __event_t *event, void *sender, void *args, void *state);

// TODO: add event subscription state
typedef struct {
    event_handler_t callback;
    void *state;
} event_subscription_t;

typedef struct __event_t {
    debug_name();
    len_t subscriber_count;
    event_subscription_t *subscriptions;
    void(*on_emit_result)(void *result);
    struct __event_t *chain_event;
    event_handler_t chain_handler;
} event_t;

typedef struct {
    event_t *event;
    void *sender;
    void *args;
    void *state;
    code_t return_code;
    void *result;
} event_args_t; // TODO: replace event handler args with this? remove return value and use result?

typedef struct {
    void *prev_value;
    void *new_value;
    datatype_t datatype;
} value_changed_event_args_t;

typedef struct {
    float prev_value;
    float new_value;
} float_changed_event_args_t;

typedef struct __event_manager {
    hashtable_t events;
    unsigned int count;
    bool auto_create;
    bool is_enabled;
    void *impl;
    arraylist_t supported_events;
} event_manager_t;


#endif