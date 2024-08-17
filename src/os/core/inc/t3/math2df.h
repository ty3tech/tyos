#pragma once

#include "t3/core.h"
#include "t3/math.h"


typedef float vector1_t;

typedef struct {
    vector1_t x;
    vector1_t y;
} vector2_t;

typedef struct {
    vector2_t pos;
    vector2_t size;
} boundsf_t;