#include "t3/events.h"



void __callback_dispose(event_callback_t *callback) {
    if (callback) {  
        tfree(callback, sizeof(event_callback_t));
    }
}

event_t *event_create() {
    event_t *event = (event_t*)talloc(sizeof(event_t));
    event->callbacks = NULL;
    event->subscribers = 0;
    return event;
}

void event_subscribe(event_t *event, void *(*callback)(void *sender, void *args), void *state) {
    event->subscribers++;
    event->callbacks = trealloc(event->callbacks, sizeof(event_callback_t) * event->subscribers);
}

bool event_unsubscribe(event_t *event, void *(*callback)(void *sender, void *args)) {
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
        event->callbacks = trealloc(event->callbacks, sizeof(event_callback_t) * event->subscribers);
        return true;
    } else {
        return false;
    }
}

void event_emit(event_t *event, void *sender, void *args) {
    for (int i = 0; i < event->subscribers; i++) {
        event->callbacks[i](sender, args);
    }
}

void event_dispose(event_t **event) {
    if (event && *event) {
        event_t *self = *event;

        if (self != NULL) {
            // TODO: verify function pointer size should be size_t
            tfree((*event)->callbacks, sizeof(size_t) * self->subscribers);
            tfree(self, sizeof(event_t));
        }
        event = NULL;
    }
}