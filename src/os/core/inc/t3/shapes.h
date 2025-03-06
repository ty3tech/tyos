#pragma once


#include "t3/core.h"


typedef enum {
    SHAPE_LINE,
    SHAPE_SQUARE,
    SHAPE_RECT,
    SHAPE_ROUND_RECT,
    SHAPE_CIRCLE,
    SHAPE_ELLIPSE,
    SHAPE_TRIANGLE,
    SHAPE_POLYGON,
    SHAPE_BOUNDS,
} shape_type_t;

typedef enum {
    ANCHOR_TOP_LEFT,
    ANCHOR_TOP_CENTER,
    ANCHOR_TOP_RIGHT,
    ANCHOR_CENTER_LEFT,
    ANCHOR_CENTER,
    ANCHOR_CENTER_RIGHT,
    ANCHOR_BOTTOM_LEFT,
    ANCHOR_BOTTOM_CENTER,
    ANCHOR_BOTTOM_RIGHT,
} anchor_t;

typedef enum {
    SHAPE_PRECISION_UNKNOWN,
    SHAPE_PRECISION_INT16,
    SHAPE_PRECISION_INT32,
    SHAPE_PRECISION_FLOAT32,
    SHAPE_PRECISION_FLOAT64,
} shape_precision_t;

typedef struct {
    shape_type_t type;
    void *data;
    shape_precision_t precision;
} shape_t;


