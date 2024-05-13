#ifdef T3_MOD_CORE_EVENTS

#pragma once

#include "t3/core.h"
#include "t3/bin.h"
#include "t3/shared/hash.h"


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

typedef struct {
    hashtable_t *events;
    unsigned int count;
    bool auto_create;
    void *impl;
} event_manager_t;


event_t *event_create();
event_t *event_init(event_t *self);
code_t event_subscribe(event_t *event, event_callback_d callback);
bool event_unsubscribe(event_t *event, event_callback_d callback);
void event_emit(event_t *event, void *sender, void *args);
void event_dispose(event_t **event);


void event_manager_init(event_manager_t *self, datatype_t key_type, 
    int(*key_compare)(void *, void *));
event_t *event_manager_add_event(event_manager_t *self, void *id);
code_t event_manager_subscribe(event_manager_t *self, void *id, event_callback_d callback);
bool event_manager_unsubscribe(event_manager_t *self, void *id, event_callback_d callback);
void event_manager_emit(event_manager_t *self, void *id, void *sender, void *args);
void event_manager_dispose(event_manager_t *self);

#endif