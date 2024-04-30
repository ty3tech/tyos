#pragma once

#include "t3/core.h"
#include "t3/math.h"


typedef float point_t;

typedef struct {
    point_t x;
    point_t y;
} vector2_t;

typedef struct {
    vector2_t pos;
    vector2_t size;
} bounds_t;