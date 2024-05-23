#ifdef T3_MOD_CORE_EVENTS

#include "t3/events.h"
#include "t3/log.h"


event_t *event_create() {
    event_t *self = (event_t*)talloc(sizeof(event_t));
    return event_init(self);
}

event_t *event_init(event_t *self) {
    self->callbacks = NULL;
    self->subscribers = 0;
    return self;
}

code_t event_subscribe(event_t *event, event_callback_d callback) {
    if (event == NULL) {
        return error(CODE_NULL_REF, "event_subscribe called with NULL ref");
    }
    if (event->callbacks == NULL) {
        event->callbacks = talloc(sizeof(event_callback_d));
    } else {
        event->callbacks = trealloc(event->callbacks, sizeof(event_callback_d) * (event->subscribers + 1));
    }
    event->callbacks[event->subscribers] = callback;
    event->subscribers++;

    return CODE_SUCCESS;
}

bool event_unsubscribe(event_t *event, event_callback_d callback) {
    int ci = -1;

    for (int i = 0; i < event->subscribers; i++) {
        if (ci > -1) {
            // shift remaining callbacks back one element
            event->callbacks[i - 1] = event->callbacks[i];
        } else if ((void*)event->callbacks[i] == callback) {
            ci = i;
            event->subscribers--;
        }
    }

    if (ci > -1) {
        event->callbacks = trealloc(event->callbacks, sizeof(event_callback_d) * event->subscribers);
        return true;
    } else {
        return false;
    }
}

void event_emit(event_t *event, void *sender, void *args) {
    for (int i = 0; i < event->subscribers; i++) {
        if (event->callbacks[i] != NULL) {
            event->callbacks[i](sender, args);
        } else {
            raise_error_msgf("found NULL in event callbacks[%i]", i);
        }
    }
}

void event_dispose(event_t **event) {
    if (event && *event) {
        event_t *self = *event;

        if (self != NULL) {
            // TODO: verify function pointer size should be size_t
            tfree((*event)->callbacks, sizeof(event_callback_d) * self->subscribers);
            tfree(self, sizeof(event_t));
        }
        event = NULL;
    }
}

int __key_compare_def(void *a, void *b) {
    return (int)a - (int)b;
}

void __event_manager_init_hash(event_manager_t *self, datatype_t key_type, 
    int(*key_compare)(void *, void *)) {
    if (!hashtable_is_initialized(&self->events)) {
        len_t key_size = datatype_get_size(key_type, 0, NULL);
        hashtable_init(&self->events, key_size * 2, key_size, NULL, 
            key_compare == NULL ? &__key_compare_def : key_compare, 0);
    }
}

bool __event_manager_is_initialized(event_manager_t *self) {
    return hashtable_is_initialized(&self->events);
}

void event_manager_init(event_manager_t *self, datatype_t key_type, 
    int(*key_compare)(void *, void *)) {
    len_t key_size = datatype_get_size(key_type, 0, NULL);
    __event_manager_init_hash(self, key_type, key_compare);
    self->count = 0;
    self->auto_create = true;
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
        tfree(event, sizeof(event_t));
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
    } else {
        return error(CODE_KEY_NOT_FOUND, "event_manager_remove_event failed to find event for id %p", id);
    }
}

code_t event_manager_subscribe(event_manager_t *self, void *id, event_callback_d callback) {
    event_t *event = NULL;
    if (!hashtable_try_get(&self->events, id, (void**)&event)) {
        if (self->auto_create) {
            event = event_manager_add_event(self, id);
        }
    }
    if (event != NULL) {
        return event_subscribe(event, callback);
    } else {
        return error(CODE_KEY_NOT_FOUND, "event_manager_subscribe failed to find event for id %p", id);
    }
}

bool event_manager_unsubscribe(event_manager_t *self, void *id, event_callback_d callback) {
    event_t *event = hashtable_get(&self->events, id);
    if (event != NULL) {
        return event_unsubscribe(event, callback);
    } else {
        return false;
    }
}

void event_manager_emit(event_manager_t *self, void *id, void *sender, void *args) {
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


#endif