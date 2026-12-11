#include "t3_common.h"
#include "t3/core/events.h"
#include "t3/core/log.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/sequence.h"


#if OS_CAPS(CORE_EVENTS)


typed_queue_impl(event, queued_event);
typed_pool_impl(event, queued_event);

void *queued_event_dispose_args(event_args_t *eargs) {
    if (eargs->args != NULL) {
        // TODO: try_free?
        FREE(eargs->args);
    }
    return NULL;
}



event_t *event_create() {
    event_t *self = (event_t*)mem->alloc(sizeof(event_t));
    code_t result = event_init(self);
    if (result != CODE_SUCCESS) {
        mem->free(self);
        return NULL;
    }
    return self;
}

code_t event_init(event_t *self) {
    validate_not_null(self);
    self->subscriptions = NULL;
    self->subscriber_count = 0;
    self->on_emit_result = NULL;
    self->chain_event = NULL;
    self->chain_handler = NULL;
    return CODE_SUCCESS;
}

code_t event_subscribe(event_t *event, event_handler_t callback, void *state) {
    if (event == NULL) {
        return error(CODE_NULL_REF, "event_subscribe called with NULL ref");
    }

    // TODO: replace subscriptions with an arraylist or similar so we aren't constantly allocating?
    if (event->subscriptions == NULL) {
        event->subscriptions = mem->alloc(sizeof(event_subscription_t));
    } else {
        event->subscriptions = mem->realloc(event->subscriptions, sizeof(event_subscription_t) * (event->subscriber_count + 1));
    }
    event->subscriptions[event->subscriber_count].callback = callback;
    event->subscriptions[event->subscriber_count].state = state;
    event->subscriber_count++;

    return CODE_SUCCESS;
}

bool event_unsubscribe(event_t *event, event_handler_t callback) {
    int ci = -1;

    for (int i = 0; i < event->subscriber_count; i++) {
        if (ci > -1) {
            // shift remaining callbacks back one element
            event->subscriptions[i - 1] = event->subscriptions[i];
        } else if ((void*)event->subscriptions[i].callback == callback) {
            ci = i;
            event->subscriber_count--;
        }
    }

    if (ci > -1) {
        event->subscriptions = mem->realloc(event->subscriptions, sizeof(event_subscription_t) * event->subscriber_count);
        return true;
    } else {
        return false;
    }
}

bool event_is_subscribed(event_t *event, event_handler_t callback) {
    if (event == NULL || event->subscriptions == NULL) {
        return false;
    }

    for (int i = 0; i < event->subscriber_count; i++) {
        if ((void*)event->subscriptions[i].callback == callback) {
            return true;
        }
    }
    return false;
}

len_t event_manager_event_count(event_manager_t *self) {
    return hashtable_get_count(&self->events);
}

len_t event_manager_subscriber_count(event_manager_t *self, void *event_id) {
    event_t *event = NULL;
    if (hashtable_try_get(&self->events, event_id, (void**)&event)) {
        return event->subscriber_count;
    } else {
        return 0;
    }
}

code_t event_emit_args(event_t *event, event_args_t *eargs) {
    validatec(event != NULL && eargs != NULL, CODE_NULL_REF);
    validatec(eargs->sender != NULL, CODE_INVALID_PARAM);

    slen_t error_count = 0;
    slen_t success_count = 0;

    if (event->subscriber_count < 1) {
        return CODE_NO_CHANGE;
    }

    eargs->event = event;
    // TODO: allow the emitter to set the default return_code? or default to SUCCESS?
    // eargs->return_code = CODE_SUCCESS;
    eargs->result = NULL;
    eargs->state = NULL;

    for (int i = 0; i < event->subscriber_count; i++) {
        if (event->subscriptions[i].callback != NULL) {
            eargs->state = event->subscriptions[i].state;

            event->subscriptions[i].callback(eargs);

            if (eargs->result != NULL && event->on_emit_result != NULL) {
                event->on_emit_result(eargs->result);
            }

            success_count++;
        } else {
            error_count++;
            error(CODE_NULL_REF, "found NULL in event callbacks[%i]", i);
        }

        eargs->state = NULL;
        eargs->result = NULL;
        eargs->return_code = CODE_SUCCESS;
    }

    // TODO: should we take eargs.return_code into account when determining the final result?
    // or is that only for communicating back to the evebt emitter?
    if (event->chain_event != NULL) {
        code_t result = event_emit(event->chain_event, eargs->sender, eargs->args);
        if (result != CODE_SUCCESS) {
            error_count++;
        } else {
            success_count++;
        }
    }

    if (event->chain_handler != NULL) {
        event->chain_handler(eargs); 
    }

    if (error_count > 0 && success_count > 0) {
        return CODE_PARTIAL_SUCCESS;
    } else if (error_count > 0) {
        return CODE_ERROR;
    } else if (success_count > 0) {
        return CODE_SUCCESS;
    } else {
        return CODE_NO_CHANGE;
    }
}

code_t event_emit(event_t *event, void *sender, void *args) {
    event_args_t eargs = {
        .event = event,
        .sender = sender,
        .args = args,
    };

    return event_emit_args(event, &eargs);
}

void event_dispose(event_t *self) {
    if (self == NULL) return;

    if (self->subscriptions != NULL) {
        mem->free(self->subscriptions);
    }
    self->subscriber_count = 0;
    self->chain_event = NULL;
    self->chain_handler = NULL;
}

int __key_compare_def(void *a, void *b) {
    return (int)a - (int)b;
}



//**** ASYNC_EVENT *****/

static int64_t __async_event_alarm_callback(async_alarm_t *alarm) {
    async_event_t *aevent = (async_event_t*)alarm->state;
    try(event_emit(&aevent->event, aevent, alarm));
    return aevent->frequency;
}

code_t async_event_init(async_event_t *self, int64_t frequency) {
    event_init(&self->event);
    async_alarm_init(&self->alarm, __async_event_alarm_callback, self);
    self->alarm.callback = NULL;
    self->alarm.flags = ASYNC_ALARM_ALLOW_PAST_TIME; // by default allow past time so if the event is emitted while the system is busy it will still be emitted immediately when the system is free instead of being dropped
    self->frequency = frequency;
    return CODE_SUCCESS;
}

code_t async_event_subscribe(async_event_t *self, event_handler_t callback, void *state) {
    return event_subscribe(&self->event, callback, state);
}

bool async_event_unsubscribe(async_event_t *self, event_handler_t callback) {
    return event_unsubscribe(&self->event, callback);
}

bool async_event_is_subscribed(async_event_t *self, event_handler_t callback) {
    return event_is_subscribed(&self->event, callback);
}

void async_event_dispose(async_event_t *self) {
    event_dispose(&self->event);
    async_alarm_dispose(&self->alarm);
}




//**** EVENT_MANAGER *****/

void __event_manager_init_hash(event_manager_t *self, hashtable_key_type_t key_type, len_t key_size) {
    if (!hashtable_is_initialized(&self->events)) {
        hashtable_config_t config = HASHTABLE_CONFIG();
        config.key_type = key_type;
        config.key_size = key_size;
        debug_name_set(&config, "event_manager");
        hashtable_init(&self->events, &config);
    }
}

bool __event_manager_is_initialized(event_manager_t *self) {
    return hashtable_is_initialized(&self->events);
}

code_t event_manager_init(event_manager_t *self, event_manager_config_t *config) {
    if (config == NULL) {
        config = &EVENT_MANAGER_CONFIG();
    }
    __event_manager_init_hash(self, config->event_id_type, config->event_id_size);
    self->count = 0;
    self->auto_create = config->auto_create_events;
    self->is_enabled = config->is_enabled;
    self->impl = config->impl;

    arraylist_config_t arr_cfg = ARRAYLIST_CONFIG();
    arr_cfg.init_capacity = config->supported_events != NULL ? config->supported_events->count : 4;
    arr_cfg.item_type.datatype = hashtable_key_to_datatype(config->event_id_type);
    arraylist_init(&self->supported_events, &arr_cfg);

    if (config->supported_events != NULL) {
        event_manager_set_supported_events(self, config->supported_events);
    }
}

code_t event_manager_add_supported_event(event_manager_t *self, void *event_id) {
    return arraylist_add(&self->supported_events, event_id);
}

code_t event_manager_remove_supported_event(event_manager_t *self, void *event_id) {
    return arraylist_remove(&self->supported_events, event_id);
}

len_t event_manager_clear_supported_events(event_manager_t *self) {
    return arraylist_clear(&self->supported_events, false);
}

code_t event_manager_set_supported_events(event_manager_t *self, sequence_t *supported_event_ids) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(supported_event_ids != NULL, CODE_NULL_REF);

    event_manager_clear_supported_events(self);
    
    for (int i = 0; i < supported_event_ids->count; i++) {
        arraylist_add(&self->supported_events, supported_event_ids->items[i]);
    }

    iterator_t it;
    try_fail(hashtable_get_iterator(&self->events, &it, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_REVERSE));
    while (iterator_next(&it)) {
        hashtable_entry_t *entry = (hashtable_entry_t*)it.current;
        event_t *event = (event_t*)entry->value;
        if (!arraylist_contains(&self->supported_events, entry->key)) {
            event_dispose(event);
            hashtable_delete(&self->events, entry->key);
        }
    }

    return CODE_SUCCESS;
}

bool event_manager_is_supported(event_manager_t *self, void *event_id) {
    if (self->supported_events.count > 0) {
        return arraylist_contains(&self->supported_events, event_id);
    } else {
        if (self->auto_create) {
            return true;
        } else {
            return hashtable_contains_key(&self->events, event_id);
        }
    }
}

bool event_manager_is_empty(event_manager_t *self) {
    return self->count == 0;
}

event_t *event_manager_create_event(event_manager_t *self, void *event_id) {
    event_t *event = event_create();
    if (event == NULL) {
        error(CODE_OUT_OF_MEMORY, "event_manager_create_event failed to create event for id %p", event_id);
        return NULL;
    }
    return event_manager_add_event(self, event_id, event);
}

event_t *event_manager_add_event(event_manager_t *self, void *event_id, event_t *event) {
    if (!__event_manager_is_initialized(self)) {
        error(CODE_NULL_REF, "event_manager uninitialized");
        return NULL;
    }
    if (event == NULL) {
        warn("event_manager_add_event received NULL event, creating a new one");
        event = event_create();
    }
    if (hashtable_insert(&self->events, event_id, event) == CODE_SUCCESS) {
        self->count++;
        return event;
    } else {
        mem->free(event);
        error(CODE_KEY_EXISTS, "event_manager_add_event failed to add event for id %p", event_id);
        return NULL;
    }
}

code_t event_manager_remove_event(event_manager_t *self, void *event_id) {
    if (!__event_manager_is_initialized(self)) {
        return error(CODE_NULL_REF, "event_manager uninitialized");
    }
    if (hashtable_delete(&self->events, event_id) == CODE_SUCCESS) {
        self->count--;
        return CODE_SUCCESS;
    } else {
        return error(CODE_KEY_NOT_FOUND, "event_manager_remove_event failed to find event for id %p", event_id);
    }
}

event_t *event_manager_get_event(event_manager_t *self, void *event_id) {
    if (!__event_manager_is_initialized(self)) {
        error(CODE_NULL_REF, "event_manager uninitialized");
        return NULL;
    }
    return hashtable_get(&self->events, event_id);
}

code_t event_manager_subscribe(event_manager_t *self, void *event_id, event_handler_t callback, void *state) {
    event_t *event = NULL;
    if (!hashtable_try_get(&self->events, event_id, (void**)&event)) {
        if (self->auto_create) {
            if (self->supported_events.count > 0) {
                if (!arraylist_contains(&self->supported_events, event_id)) {
                    return error(CODE_INVALID_STATE, "event_manager_subscribe event id %p not supported", event_id);
                }
            }
            event = event_manager_create_event(self, event_id);
        }
    }
    if (event != NULL) {
        return event_subscribe(event, callback, state);
    } else {
        return error(CODE_KEY_NOT_FOUND, "event_manager_subscribe failed to find event for id %p", event_id);
    }
}

bool event_manager_unsubscribe(event_manager_t *self, void *id, event_handler_t callback) {
    event_t *event = hashtable_get(&self->events, id);
    if (event != NULL) {
        return event_unsubscribe(event, callback);
    } else {
        return false;
    }
}

bool event_manager_is_subscribed(event_manager_t *self, void *event_id, event_handler_t callback) {
    event_t *event = hashtable_get(&self->events, event_id);
    if (event != NULL) {
        return event_is_subscribed(event, callback);
    } else {
        return false;
    }
}

void event_manager_emit(event_manager_t *self, void *event_id, void *sender, void *args) {
    if (!self->is_enabled || self->events.length < 1) {
        return;
    } else if (!event_manager_is_supported(self, event_id)) {
        error(CODE_INVALID_STATE, "event_manager_emit event id %p not supported", event_id);
        return;
    }

    event_t *event = hashtable_get(&self->events, event_id);
    if (event != NULL) {
        event_emit(event, sender, args);
    }
}

code_t event_manager_emit_args(event_manager_t *self, void *event_id, event_args_t *eargs) {
    if (!self->is_enabled) {
        return CODE_UNHANDLED;
    } else if (self->events.length < 1) {
        return CODE_KEY_NOT_FOUND;
    } else if (!event_manager_is_supported(self, event_id)) {
        return error(CODE_INVALID_STATE, "event_manager_emit_args event id %p not supported", event_id);
    }

    event_t *event = hashtable_get(&self->events, event_id);
    if (event != NULL) {
        return event_emit_args(event, eargs);
    } else {
        return CODE_KEY_NOT_FOUND;
    }
}


void event_manager_dispose(event_manager_t *self) {
    if (__event_manager_is_initialized(self)) {
        hashtable_dispose(&self->events, false);
    }
    self->count = 0;
    self->impl = NULL;
}

void event_manager_set_enabled(event_manager_t *self, bool enabled) {
    self->is_enabled = enabled;
}




/********* QUEUED EVENTS *********/
#if !OS_CAPS(SYS_SCHEDULER)
event_coordinator_t *event_coordinator = NULL;
#endif

code_t event_enqueue_args(event_args_t *eargs, event_handler_t dispose_callback) {
    if (EVENT_COORDINATOR != NULL && EVENT_COORDINATOR->enqueue_event != NULL) {
        return EVENT_COORDINATOR->enqueue_event(eargs, dispose_callback);
    } else {
        if (EVENT_COORDINATOR == NULL) {
            warn("event_enqueue_args called but no event_coordinator initialized, emitting immediately");
        } else if (EVENT_COORDINATOR->enqueue_event == NULL) {
            warn("event_enqueue_args called but event_coordinator has no enqueue_event function, emitting immediately");
        }

        event_emit(eargs->event, eargs->sender, eargs->args);

        if (dispose_callback != NULL) {
            dispose_callback(eargs);
        }
    }
}

code_t event_enqueue(event_t *event, void *sender, void *args, void *state, event_handler_t dispose_callback) {
    event_args_t eargs = {
        .event = event,
        .sender = sender,
        .args = args,
        .state = state,
        .return_code = CODE_SUCCESS,
        .result = NULL
    };
    return event_enqueue_args(&eargs, dispose_callback);
}

// TODO: move these somewhere else?
code_t event_coordinator_init(event_coordinator_t *self, 
    code_t (*enqueue_event)(event_args_t *eargs, event_handler_t dispose_callback), 
    void (*process_queued_events)()) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(enqueue_event != NULL, CODE_NULL_REF);
    validatec(process_queued_events != NULL, CODE_NULL_REF);

    self->enqueue_event = enqueue_event;
    self->process_queued_events = process_queued_events;

#if !OS_CAPS(SYS_SCHEDULER)
    if (event_coordinator != NULL) {
        return error(CODE_PARTIAL_SUCCESS, "an event_coordinator already initialized, to replace it first call event_coordinator_dispose");
    }
    event_coordinator = self;
#endif
    
    return CODE_SUCCESS;
}


#endif