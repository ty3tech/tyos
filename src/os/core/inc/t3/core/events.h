#pragma once

#include "t3_common.h"
#include "t3/events.h"
#include "t3/core/time.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/queue.h"
#include "t3/containers/pool.h"
#include "t3/containers/array.h"
#include "t3/containers/sequence.h"


#if OS_CAPS(CORE_EVENTS)



typedef struct {
    bool is_enabled;
    bool auto_create_events;
    hashtable_key_type_t event_id_type;
    len_t event_id_size;
    sequence_t *supported_events;
    void *impl;
} event_manager_config_t;

#define EVENT_MANAGER_CONFIG_DEFAULTS \
    .is_enabled = true, \
    .auto_create_events = true, \
    .event_id_type = HASHTABLE_KEY_PTR, \
    .event_id_size = 0, \
    .supported_events = NULL, \
    .impl = NULL
#define EVENT_MANAGER_CONFIG(...) CONFIG(event_manager_config_t, EVENT_MANAGER_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))


typedef struct {
    code_t (*enqueue_event)(event_args_t *eargs, event_handler_t dispose_callback);
    void (*process_queued_events)();
} event_coordinator_t;

typedef struct __queued_event {
    event_t *event;
    void *sender;
    void *args;
    void *state;
    event_handler_t dispose_callback;
} queued_event_t;

// TODO: async_event_t would be like an async_alarm that can have multiple subscribers and can be emitted immediately or scheduled like an alarm. 
// could be useful for things like a systick event that you want to subscribe to but don't want to handle in an IRQ handler, 
// instead you want to handle it in the main loop when it's safe to do so.
typedef struct __async_event {
    event_t event;
    async_alarm_t alarm;
    int64_t frequency;
} async_event_t;

typed_queue_def(event, queued_event);
typed_pool_def(event, queued_event);

typedef code_t (*enqueue_event_handler_t)(event_args_t *eargs, event_handler_t dispose_callback);


#if !OS_CAPS(SYS_SCHEDULER)
#ifndef EVENT_COORDINATOR
extern event_coordinator_t *event_coordinator;
#define EVENT_COORDINATOR event_coordinator
#endif
#else
#define EVENT_COORDINATOR ((event_coordinator_t *)NULL)
#endif


event_t *event_create();
code_t event_init(event_t *self);
code_t event_subscribe(event_t *event, event_handler_t callback, void *state);
bool event_unsubscribe(event_t *event, event_handler_t callback);
bool event_is_subscribed(event_t *event, event_handler_t callback);
code_t event_emit(event_t *event, void *sender, void *args);
code_t event_emit_args(event_t *event, event_args_t *eargs);
void event_dispose(event_t *event);

code_t async_event_init(async_event_t *self, int64_t frequency);
code_t async_event_subscribe(async_event_t *event, event_handler_t callback, void *state);
bool async_event_unsubscribe(async_event_t *event, event_handler_t callback);
bool async_event_is_subscribed(async_event_t *event, event_handler_t callback);
code_t async_event_emit(async_event_t *event, void *sender, void *args);
code_t async_event_emit_args(async_event_t *event, event_args_t *eargs);
void async_event_dispose(async_event_t *event);

code_t event_manager_init(event_manager_t *self, event_manager_config_t *config);
len_t event_manager_event_count(event_manager_t *self);
len_t event_manager_subscriber_count(event_manager_t *self, void *event_id);
// ALLOCS
event_t *event_manager_create_event(event_manager_t *self, void *id);
event_t *event_manager_add_event(event_manager_t *self, void *id, event_t *event);
event_t *event_manager_get_event(event_manager_t *self, void *event_id);
code_t event_manager_subscribe(event_manager_t *self, void *id, event_handler_t callback, void *state);
bool event_manager_unsubscribe(event_manager_t *self, void *id, event_handler_t callback);
void event_manager_emit(event_manager_t *self, void *id, void *sender, void *args);
code_t event_manager_emit_args(event_manager_t *self, void *event_id, event_args_t *eargs);
void event_manager_set_enabled(event_manager_t *self, bool enabled);
code_t event_manager_add_supported_event(event_manager_t *self, void *event_id);
code_t event_manager_remove_supported_event(event_manager_t *self, void *event_id);
len_t event_manager_clear_supported_events(event_manager_t *self);
code_t event_manager_set_supported_events(event_manager_t *self, sequence_t *supported_event_ids);
bool event_manager_is_supported(event_manager_t *self, void *event_id);
bool event_manager_is_empty(event_manager_t *self);
bool event_manager_is_subscribed(event_manager_t *self, void *event_id, event_handler_t callback);
void event_manager_dispose(event_manager_t *self);


code_t event_coordinator_init(event_coordinator_t *self, 
    code_t (*enqueue_event)(event_args_t *eargs, event_handler_t dispose_callback), 
    void (*process_queued_events)());
code_t event_enqueue(event_t *event, void *sender, void *args, void *state, event_handler_t dispose_callback);
code_t event_enqueue_args(event_args_t *eargs, event_handler_t dispose_callback);
void *queued_event_dispose_args(event_args_t *eargs);


#endif