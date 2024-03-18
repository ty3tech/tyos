#pragma once

#include "t3/core.h"

struct __event_callback {
    void *(*callback)(struct __event_callback, void *state, void *args);
    void *state;
};
typedef struct __event_callback event_callback_t;

typedef struct {
    event_callback_t *callbacks;
    uint32_t subscribers;
} event_t;


event_t *event_create();
void event_subscribe(event_t *event, void *(*callback)(struct __event_callback, void *state, void *args), void *state);
bool event_unsubscribe(event_t *event, void *(*callback)(struct __event_callback, void *state, void *args));
void event_emit(event_t *event, void *args);
void event_dispose(event_t **event);
