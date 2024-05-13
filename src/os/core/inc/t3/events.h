#ifdef T3_MOD_CORE_EVENTS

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



typedef void (*event_callback_d)(void *sender, void *args);

typedef struct __event_t {
    uint32_t subscribers;
    event_callback_d *callbacks;
    // void(**callbacks)(void *sender, void *args);
    // event_callback_t *callbacks;
} event_t;


event_t *event_create();
event_t *event_init(event_t *self);
code_t event_subscribe(event_t *event, event_callback_d callback);
bool event_unsubscribe(event_t *event, event_callback_d callback);
void event_emit(event_t *event, void *sender, void *args);
void event_dispose(event_t **event);

#endif