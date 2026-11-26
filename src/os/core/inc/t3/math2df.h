#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/shapes.h"
#include "t3/nullable.h"


#if OS_CAPS(CORE_MATH2DF)

// TODO: configurable shape precision? 32 or 64 bit?


// TODO: decide between ptf and vector paradigm for representing points and vectors as floating-point types
typedef float vector1_t;
// a relative coordinate, between 0.0 and 1.0, typically used for normalized positions or sizes
typedef float pt1f_t;
// a relative coordinate, between 0.0 and 1.0, typically used for normalized positions or sizes
typedef float dimf_t;

typedef struct {
    pt1f_t x;
    pt1f_t y;
} pt2f_t;
#define PT2F(_x, _y) ((pt2f_t){.x = _x, .y = _y})

typedef struct {
    dimf_t x;
    dimf_t y;
} dim2f_t;
#define SIZEF(_x, _y) ((dim2f_t){.x = _x, .y = _y})

typedef struct {
    vector1_t x;
    vector1_t y;
} vector2_t;
#define VECTOR2(_x, _y) ((vector2_t){.x = _x, .y = _y})

// TODO: have dedicated size struct or just use vector2 for size and location?
// typedef struct {
//     vector1_t width;
//     vector1_t height;
// } size2f_t;

typedef struct {
    vector2_t pos;
    vector2_t size;
    anchor_t anchor;
} bounds2f_t;
#define BOUNDS2F(_x, _y, _w, _h, _a) ((bounds2f_t){ .pos = { .x = _x, .y = _y }, .size = { .width = _w, .height = _h }, .anchor = _a })

typedef struct {
    vector2_t center;
    vector1_t size;
} square2f_t;
#define SQUARE2F(_x, _y, _s) ((square2f_t){ .center = { .x = _x, .y = _y }, .size = _s })

typedef struct {
    vector2_t tl;
    vector2_t br;
} rect2f_t;
#define RECT2F(_x, _y, _w, _h) ((rect2f_t){ .tl = { .x = _x, .y = _y }, .br = { .x = (_x + _w), .y = (_y + _h) }})

typedef struct {
    rect2f_t rect;
    vector1_t r;
} round_rect2f_t;
#define ROUND_RECT2F(_r, _x, _y, _w, _h) ((round_rect2f_t){ .r = _r, .rect = { .tl = { .x = _x, .y = _y }, .br = { .x = (_x + _w), .y = (_y + _h) }}})

typedef struct {
    vector2_t start;
    vector2_t end;
} line2f_t;
#define LINE2F(_x0, _y0, _x1, _y1) ((line2f_t){ .start = { .x = _x0, .y = _y0 }, .end = { .x = _x1, .y = _y1 }})

typedef struct {
    vector2_t center;
    vector1_t radius;
} circle2f_t;

typedef struct {
    vector2_t center;
    vector2_t radius;
} ellipse2f_t;

typedef struct {
    vector2_t p0;
    vector2_t p1;
    vector2_t p2;
} triangle2f_t;

typedef struct {
    vector2_t *pts;
    len_t pt_count;
} polygon2f_t;

typedef struct {
    vector1_t top;
    vector1_t right;
    vector1_t bottom;
    vector1_t left;
} spacingf_t;

typedef nullable_float_t nullable_vector1_t;

typedef struct {
    nullable_vector1_t x;
    nullable_vector1_t y;
} nullable_vector2_t;

// typedef struct {
//     nullable_vector1_t x;
//     nullable_vector1_t y;
// } nullable_size2f_t;

typedef struct {
    nullable_vector2_t pos;
    nullable_vector2_t size;
    anchor_t anchor;
} nullable_bounds2f_t;



vector1_t vector1_lerp(vector1_t a, vector1_t b, vector1_t t);
int vector1_range_format(vector1_t value, vector1_t min, vector1_t max, range_format_style_t style, char *buf, size_t buf_len);

vector2_t vector2(vector1_t x, vector1_t y);
bool vector2_eq(vector2_t a, vector2_t b);
vector2_t vector2_add1(vector2_t a, vector1_t b);
vector2_t vector2_add2(vector2_t a, vector2_t b);
vector2_t vector2_sub1(vector2_t a, vector1_t b);
vector2_t vector2_sub2(vector2_t a, vector2_t b);
vector2_t vector2_div1(vector2_t a, vector1_t b);
vector2_t vector2_div2(vector2_t a, vector2_t b);
vector2_t vector2_mul1(vector2_t a, vector1_t b);
vector2_t vector2_mul2(vector2_t a, vector2_t b);
vector2_t vector2_max(vector2_t a, vector2_t b);
vector2_t vector2_min(vector2_t a, vector2_t b);
vector2_t vector2_abs(vector2_t vec);
vector1_t vector2_dot(vector2_t a, vector2_t b);
vector1_t vector2_cross(vector2_t a, vector2_t b);
vector1_t vector2_mag(vector2_t vec);
vector1_t vector2_mag_sq(vector2_t vec);
vector2_t vector2_norm(vector2_t vec);
vector2_t vector2_lerp(vector2_t a, vector2_t b, float t);
bool vector2_is_zero(vector2_t vec);
vector2_t vector2_rotate(vector2_t vec, vector1_t angle);
vector2_t vector2_rotate_90(vector2_t vec);
vector2_t vector2_rotate_180(vector2_t vec);
vector2_t vector2_rotate_270(vector2_t vec);
vector2_t vector2_reflect(vector2_t v, vector2_t normal);
vector2_t vector2_project(vector2_t v, vector2_t onto);
vector2_t vector2_perpendicular(vector2_t v);
vector1_t vector2_angle_between(vector2_t a, vector2_t b);
int vector2_range_format(vector2_t value, vector2_t min, vector2_t max, range_format_style_t style, char *buf, size_t buf_len);

// TODO: what is the anchor point of bounds? top-left? center? needs to be configurable??
bounds2f_t rect2f_to_boundsf(rect2f_t *rect);
bool rect2f_contains_pt(rect2f_t *rect, vector2_t pt);
void rect2f_constrict_pt(rect2f_t *rect, vector2_t *pt);
vector1_t rect2f_width(rect2f_t *self);
vector1_t rect2f_height(rect2f_t *self);

bounds2f_t boundsf(vector2_t pos, vector2_t size);
bool bounds2f_eq(bounds2f_t a, bounds2f_t b);
bounds2f_t bounds2f_add(bounds2f_t a, bounds2f_t b);
bounds2f_t bounds2f_sub(bounds2f_t a, bounds2f_t b);
bounds2f_t bounds2f_div(bounds2f_t a, vector1_t b);
bounds2f_t bounds2f_mul(bounds2f_t a, vector1_t b);
bounds2f_t bounds2f_max(bounds2f_t a, bounds2f_t b);
bounds2f_t bounds2f_min(bounds2f_t a, bounds2f_t b);
bounds2f_t bounds2f_abs(bounds2f_t bounds);
vector1_t bounds2f_area(bounds2f_t bounds);
vector1_t bounds2f_perimeter(bounds2f_t bounds);
vector1_t bounds2f_aspect_ratio(bounds2f_t bounds);
vector2_t bounds2f_center(bounds2f_t bounds);
vector2_t bounds2f_tl(bounds2f_t bounds);
vector2_t bounds2f_tr(bounds2f_t bounds);
vector2_t bounds2f_bl(bounds2f_t bounds);
vector2_t bounds2f_br(bounds2f_t bounds);
vector2_t bounds2f_size(bounds2f_t bounds);
vector2_t bounds2f_half_size(bounds2f_t bounds);
vector2_t bounds2f_half_center(bounds2f_t bounds);
vector2_t bounds2f_half_tl(bounds2f_t bounds);
vector2_t bounds2f_half_tr(bounds2f_t bounds);
vector2_t bounds2f_half_bl(bounds2f_t bounds);
vector2_t bounds2f_half_br(bounds2f_t bounds);
bounds2f_t bounds2f_offset(bounds2f_t bounds, vector2_t vec);
bounds2f_t bounds2f_expand(bounds2f_t bounds, vector2_t size);
bool bounds2f_contains_pt(bounds2f_t bounds, vector2_t pt);
bool bounds2f_collide(bounds2f_t bounds, bounds2f_t other);
void bounds2f_constrict_pt(bounds2f_t *bounds, vector2_t *pt);
bounds2f_t bounds2f_constrict(bounds2f_t bounds, bounds2f_t other);
rect2f_t bounds2f_to_rect2f(bounds2f_t *bounds);

bounds2f_t shapef_bounds(shape_t *shape);
code_t shapef_copy(shape_t *dst, shape_t *src);
shape_t shapef_clone(shape_t *shape);
rect2f_t shapef_rect(shape_t *shape);
// TODO: implement shape functions for floating point shapes
code_t shapef_offset(shape_t *shape, vector2_t offset);
code_t shapef_resize(shape_t *shape, vector2_t new_size);

#endif