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

#endif