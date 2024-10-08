#if OS_CAPS_CORE_EVENTS

#pragma once

#include "common.h"
#include "t3/containers/hashtable.h"


struct __event_t;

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
} event_t;

typedef struct __event_manager {
    hashtable_t events;
    unsigned int count;
    bool auto_create;
    void *impl;
} event_manager_t;





event_t *event_create();
event_t *event_init(event_t *self);
code_t event_subscribe(event_t *event, event_callback_t callback, void *state);
bool event_unsubscribe(event_t *event, event_callback_t callback);
void event_emit(event_t *event, void *sender, void *args);
void event_dispose(event_t **event);


void event_manager_init(event_manager_t *self, hashtable_key_type_t key_type);
len_t event_manager_event_count(event_manager_t *self);
len_t event_manager_subscriber_count(event_manager_t *self, void *event_id);
event_t *event_manager_add_event(event_manager_t *self, void *id);
code_t event_manager_subscribe(event_manager_t *self, void *id, event_callback_t callback, void *state);
bool event_manager_unsubscribe(event_manager_t *self, void *id, event_callback_t callback);
void event_manager_emit(event_manager_t *self, void *id, void *sender, void *args);
void event_manager_dispose(event_manager_t *self);

#endif