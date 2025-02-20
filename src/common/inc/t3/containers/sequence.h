#pragma once


#include "t3_common.h"


typedef struct {
    void **items;
    len_t count;
} sequence_t;

#define SEQUENCE_CONFIG_DEFAULT \
    .items = NULL, \
    .count = 0

#define SEQUENCE_CONFIG(...) ((sequence_config_t){ \
    SEQUENCE_CONFIG_DEFAULT, \
    __VA_ARGS__ \
})

#define SEQUENCE(...) ((sequence_t){ \
    .items = (void *[]){__VA_ARGS__}, \
    .count = sizeof((void *[]){__VA_ARGS__}) / sizeof(void *) \
})
