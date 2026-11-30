#pragma once


#include "t3/core.h"
#include "t3/math2d.h"
#include "t3/math2df.h"

// TODO: Should shapes be moved into the GUI library? they can be used non-visually as well...

#if OS_CAPS(CORE_SHAPES)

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
    SHAPE_TYPE_COUNT,
} shape_type_t;

#define SHAPE_NAME(type) \
    ((type) == SHAPE_LINE ? "LINE" : \
    (type) == SHAPE_SQUARE ? "SQUARE" : \
    (type) == SHAPE_RECT ? "RECT" : \
    (type) == SHAPE_ROUND_RECT ? "ROUND_RECT" : \
    (type) == SHAPE_CIRCLE ? "CIRCLE" : \
    (type) == SHAPE_ELLIPSE ? "ELLIPSE" : \
    (type) == SHAPE_TRIANGLE ? "TRIANGLE" : \
    (type) == SHAPE_POLYGON ? "POLYGON" : \
    (type) == SHAPE_BOUNDS ? "BOUNDS" : \
    "UNKNOWN")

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


shape_t shape_create(shape_type_t type, shape_precision_t precision, void *shape_data);
code_t shape_init(shape_t *shape, shape_type_t type, shape_precision_t precision, void *shape_data);
// WARNING: allocates
code_t shape_copy(shape_t *dst, shape_t *src);
// WARNING: allocates
shape_t shape_clone(shape_t *shape);


#if OS_CAPS(CORE_MATH2D)

bounds2_t shape_get_bounds(shape_t *shape);
rect2_t shape_get_rect(shape_t *shape);
pt2_t shape_get_center(shape_t *shape); 
code_t shape_offset(shape_t *shape, pt2_t offset);
code_t shape_resize(shape_t *shape, size2_t new_size);

#endif


#if OS_CAPS(CORE_MATH2DF)

bounds2f_t shape_get_boundsf(shape_t *shape);
rect2f_t shape_get_rectf(shape_t *shape);
vector2_t shape_get_centerf(shape_t *shape);
code_t shape_offsetf(shape_t *shape, vector2_t offset);
code_t shape_resizef(shape_t *shape, vector2_t new_size);

#endif

#endif