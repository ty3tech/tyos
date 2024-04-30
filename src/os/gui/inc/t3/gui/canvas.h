#pragma once


#include "t3/core.h"
#include "t3/math2d.h"


typedef unsigned char bitdepth_t;
typedef unsigned short pt1d_t;
typedef unsigned int color_t;

typedef struct {
    pt1d_t x;
    pt1d_t y;
} pt2d_t;

typedef pt2d_t px_t;


typedef struct canvas {
    signed char x_pos;
    signed char y_pos;
} coordinate_system_t;


typedef struct {
    bounds_t bounds;
    bitdepth_t bitdepth;
} canvas_t;