#pragma once

#include "t3/core.h"
#include "t3/math.h"


typedef int16_t pt1_t;
typedef int16_t dim_t; // TODO: dim1_t?

typedef struct {
    pt1_t x;
    pt1_t y;
} pt2_t;

typedef struct {
    dim_t width;
    dim_t height;
} size2_t; // TODO: dim2_t?

typedef struct {
    pt2_t pos;
    size2_t size;
} bounds2_t;

typedef struct {
    pt2_t tl;
    pt2_t br;
} rect2_t;


pt2_t pt2_add(pt2_t a, pt2_t b);
pt2_t pt2_sub(pt2_t a, pt2_t b);
pt2_t pt2_div(pt2_t a, pt1_t b);


size2_t size2_div(size2_t size, pt1_t div);


rect2_t rect2(pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1);
bounds2_t rect_to_bounds(rect2_t *rect);
bool rect_contains_pt(rect2_t *rect, pt2_t pt);
void rect_constrict_pt(rect2_t *rect, pt2_t *pt);
dim_t rect_width(rect2_t *self);
dim_t rect_height(rect2_t *self);

rect2_t bounds_to_rect(bounds2_t *bounds);
bool bounds_contains_pt(bounds2_t *bounds, pt2_t pt);
bool bounds_collide(bounds2_t *bounds, bounds2_t *other);
void bounds_constrict_pt(bounds2_t *bounds, pt2_t *pt);
