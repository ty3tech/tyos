#pragma once

#include "t3_common.h"


typedef enum {
    CONCURRENT_ENTITY_TYPE_NONE,
    CONCURRENT_ENTITY_TYPE_PROCESS,
    CONCURRENT_ENTITY_TYPE_THREAD,
    // TODO: where to draw the line here?
    CONCURRENT_ENTITY_TYPE_SUBROUTINE,
    CONCURRENT_ENTITY_TYPE_TASK,
    CONCURRENT_ENTITY_TYPE_ISR,
    CONCURRENT_ENTITY_TYPE_TIMER,
    CONCURRENT_ENTITY_TYPE_EVENT,
    CONCURRENT_ENTITY_TYPE_ALARM,
    CONCURRENT_ENTITY_TYPE_CUSTOM,
} concurrent_entity_type_t;

typedef struct {
    concurrent_entity_type_t entity_type;
    impl_t impl;
} concurrent_entity_t;



