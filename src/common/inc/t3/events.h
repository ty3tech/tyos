#pragma once

#include "t3_common.h"
#include "t3/containers/arraylist.h"
#include "t3/containers/hashtable.h"


#if OS_CAPS(CORE_EVENTS)

// __event is already defined somewhere else so we use __event_t even though it breaks the naming convention
typedef struct __event_t event_t;
typedef struct __event_args event_args_t;

// TODO: remove return value from event callback?
typedef void (*event_handler_t)(event_args_t *eargs);

// TODO: add event subscription state
typedef struct {
    event_handler_t callback;
    void *state;
} event_subscription_t;

// struct name cannot be __event because it is already defined elsewhere
typedef struct __event_t {
    debug_name()
    len_t subscriber_count;
    event_subscription_t *subscriptions;
    event_handler_t on_emit_result;
    struct __event_t *chain_event;
    event_handler_t chain_handler;
} event_t;

typedef struct __event_args {
    event_t *event;
    void *sender;
    void *args;
    void *state;
    code_t return_code;
    void *result;
} event_args_t; // TODO: replace event handler args with this? remove return value and use result?

#define EVENT_ARGS(_event, _sender, _args, _state) ((event_args_t){ \
    .event = _event, \
    .sender = _sender, \
    .args = _args, \
    .state = _state, \
    .return_code = CODE_SUCCESS, \
    .result = NULL \
})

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