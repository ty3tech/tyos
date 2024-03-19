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

void event_subscribe(event_t *event, void *(*callback)(struct __event_callback, void *state, void *args), void *state) {
    event_callback_t *ec = (event_callback_t*)talloc(sizeof(event_callback_t));
    ec->callback = callback;
    ec->state = state;
    event->subscribers++;
    event->callbacks = trealloc(event->callbacks, sizeof(event_callback_t) * event->subscribers);
}

bool event_unsubscribe(event_t *event, void *(*callback)(struct __event_callback, void *state, void *args)) {
    int ci = -1;

    for (int i = 0; i < event->subscribers; i++) {
        if (ci > -1) {
            // shift remaining callbacks back one element
            event->callbacks[i - 1] = event->callbacks[i];
        } else if (event->callbacks[i].callback == callback) {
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

void event_emit(event_t *event, void *args) {
    for (int i = 0; i < event->subscribers; i++) {
        event->callbacks[i].callback(event->callbacks[i], event->callbacks[i].state, args);
    }
}

void event_dispose(event_t **event) {
    if (event && *event) {
        for (int i = 0; i < (*event)->subscribers; i++) {
            __callback_dispose(&(*event)->callbacks[i]);
        }

        tfree((*event)->callbacks, sizeof(event_callback_t) * (*event)->subscribers);
        tfree(*event, sizeof(event_t));
        event = NULL;
    }
}