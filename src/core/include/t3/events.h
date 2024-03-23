#pragma once

#include "t3/core.h"


// TODO: macro based event creation with typed handlers
#define make_event(Tret, name, Targs...) \
typedef struct __##name##_event { \
    uint8_t subscribers; \
    Tret(**callbacks)(Targs); \
} name##_e

#define event(name) \
    name##_e name


typedef struct __event_callback {
    void (*callback)(struct __event_callback, void *state, void *args);
    void *state;
} event_callback_t;

typedef struct __event_t {
    uint32_t subscribers;
    void(**callbacks)(void *sender, void *args);
    // event_callback_t *callbacks;
} event_t;


event_t *event_create();
void event_subscribe(event_t *event, void *(*callback)(void *sender, void *args), void *state);
bool event_unsubscribe(event_t *event, void *(*callback)(void *sender, void *args));
void event_emit(event_t *event, void *sender, void *args);
void event_dispose(event_t **event);
