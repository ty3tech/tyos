#include "t3_common.h"
#include "t3/core/events.h"
#include "t3/core/log.h"
#include "t3/core/containers/hashtable.h"

#if OS_CAPS(CORE_EVENTS)


typed_queue_impl(event, queued_event);
typed_pool_impl(event, queued_event);

void *queued_event_dispose_args(event_t *event, void *sender, void *args, void *state) {
    if (args != NULL) {
        // TODO: try_free?
        mem->free(args);
    }
    return NULL;
}



event_t *event_create() {
    event_t *self = (event_t*)mem->alloc(sizeof(event_t));
    return event_init(self);
}

event_t *event_init(event_t *self) {
    self->subscriptions = NULL;
    self->subscriber_count = 0;
    self->on_emit_result = NULL;
    self->chain_event = NULL;
    self->chain_handler = NULL;
    return self;
}

code_t event_subscribe(event_t *event, event_handler_t callback, void *state) {
    if (event == NULL) {
        return error(CODE_NULL_REF, "event_subscribe called with NULL ref");
    }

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

void event_emit(event_t *event, void *sender, void *args) {
    void *result = NULL;
    for (int i = 0; i < event->subscriber_count; i++) {
        if (event->subscriptions[i].callback != NULL) {
            result = event->subscriptions[i].callback(event, sender, args, event->subscriptions[i].state);

            if (result != NULL && event->on_emit_result != NULL) {
                event->on_emit_result(result);
            }
        } else {
            error(CODE_NULL_REF, "found NULL in event callbacks[%i]", i);
        }
    }
    if (event->chain_event != NULL) {
        event_emit(event->chain_event, sender, args);
    }
    if (event->chain_handler != NULL) {
        event->chain_handler(event, sender, args, NULL);
    }
}

void event_dispose(event_t **event) {
    if (event && *event) {
        event_t *self = *event;

        if (self != NULL) {
            mem->free((*event)->subscriptions);
            mem->free(self);
        }
        event = NULL;
    }
}

int __key_compare_def(void *a, void *b) {
    return (int)a - (int)b;
}

void __event_manager_init_hash(event_manager_t *self, hashtable_key_type_t key_type) {
    if (!hashtable_is_initialized(&self->events)) {
        hashtable_config_t config = hashtable_config_default();
        config.key_type = key_type;
        debug_name_set(&config, "event_manager");
        hashtable_init(&self->events, &config);
    }
}

bool __event_manager_is_initialized(event_manager_t *self) {
    return hashtable_is_initialized(&self->events);
}

void event_manager_init(event_manager_t *self, hashtable_key_type_t key_type) {
    __event_manager_init_hash(self, key_type);
    self->count = 0;
    self->auto_create = true;
    self->is_enabled = true;
    self->impl = NULL;
}

event_t *event_manager_add_event(event_manager_t *self, void *id) {
    if (!__event_manager_is_initialized(self)) {
        error(CODE_NULL_REF, "event_manager uninitialized");
        return NULL;
    }
    event_t *event = event_create();
    if (hashtable_insert(&self->events, id, event) == CODE_SUCCESS) {
        self->count++;
        return event;
    } else {
        mem->free(event);
        error(CODE_KEY_EXISTS, "event_manager_add_event failed to add event for id %p", id);
        return NULL;
    }
}

code_t event_manager_remove_event(event_manager_t *self, void *id) {
    if (!__event_manager_is_initialized(self)) {
        return error(CODE_NULL_REF, "event_manager uninitialized");
    }
    if (hashtable_remove(&self->events, id) == CODE_SUCCESS) {
        self->count--;
        return CODE_SUCCESS;
    } else {
        return error(CODE_KEY_NOT_FOUND, "event_manager_remove_event failed to find event for id %p", id);
    }
}

code_t event_manager_subscribe(event_manager_t *self, void *id, event_handler_t callback, void *state) {
    event_t *event = NULL;
    if (!hashtable_try_get(&self->events, id, (void**)&event)) {
        if (self->auto_create) {
            event = event_manager_add_event(self, id);
        }
    }
    if (event != NULL) {
        return event_subscribe(event, callback, state);
    } else {
        return error(CODE_KEY_NOT_FOUND, "event_manager_subscribe failed to find event for id %p", id);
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

void event_manager_emit(event_manager_t *self, void *id, void *sender, void *args) {
    if (!self->is_enabled) {
        return;
    }

    event_t *event = hashtable_get(&self->events, id);
    if (event != NULL) {
        event_emit(event, sender, args);
    }
}

void event_manager_dispose(event_manager_t *self) {
    if (__event_manager_is_initialized(self)) {
        hashtable_dispose(&self->events);
    }
    self->count = 0;
    self->impl = NULL;
}

void event_manager_set_enabled(event_manager_t *self, bool enabled) {
    self->is_enabled = enabled;
}


#endif