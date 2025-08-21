#pragma once

#include "t3/core.h"
#include "t3/math.h"
#include "t3/nullable.h"
#include "t3/shapes.h"


#if OS_CAPS(CORE_MATH2D)


// determines whether 'contains' functions consider an exact fit a match? e.g. a rect x=0,y=0,w=50,h=30 'contains' a second rect of x=0,y=0,w=50,h=30
// or does the second rect need to be strictly inside the first? e.g. x=1,y=1,w=48,h=48
// 0 = exact fit is a match, 1 = strict containment required
#define CFG_MATH2D_CONTAINS_MODE_STRICT 0

// TODO: configurable shape precision? 16, 32 or 64 bit?
// TODO: or do we need to support multiple at once? i.e. pt16, pt32, size16, size32, etc.
typedef int16_t pt1_t; // TODO: pt_t?
typedef uint16_t upt1_t; // TODO: pt_t?
typedef int16_t dim_t; // TODO: dim1_t?
typedef uint16_t udim_t; // TODO: dim1_t?



typedef struct {
    pt1_t x;
    pt1_t y;
} pt2_t;
#define PT2(_x, _y) ((pt2_t){.x = _x, .y = _y})
#define PT2_ZERO PT2(0, 0)

typedef struct {
    dim_t width;
    dim_t height;
} size2_t; // TODO: dim2_t?
#define SIZE2(_w, _h) ((size2_t){.width = _w, .height = _h})
#define SIZE2_ZERO SIZE2(0, 0)

typedef struct {
    pt2_t pos;
    size2_t size;
    anchor_t anchor;
} bounds2_t;
#define BOUNDS2(_x, _y, _w, _h, _a) ((bounds2_t){ .pos = { .x = _x, .y = _y }, .size = { .width = _w, .height = _h }, .anchor = _a })
#define BOUNDS2_EMPTY ((bounds2_t){ .pos = { .x = 0, .y = 0 }, .size = { .width = 0, .height = 0 }, .anchor = ANCHOR_TOP_LEFT })

typedef struct {
    pt2_t center;
    dim_t size;
} square2_t;
#define SQUARE2(_x, _y, _s) ((square2_t){ .center = { .x = _x, .y = _y }, .size = _s })

typedef struct {
    pt2_t tl;
    pt2_t br;
} rect2_t;
#define RECT2(_x, _y, _w, _h) ((rect2_t){ .tl = { .x = _x, .y = _y }, .br = { .x = (_x + _w), .y = (_y + _h) }})

typedef enum {
    CORNER_NONE = 0,
    CORNER_TOP_LEFT = 1,
    CORNER_TOP_RIGHT = 2,
    CORNER_BOTTOM_LEFT = 4,
    CORNER_BOTTOM_RIGHT = 8,
} corners_t;

typedef struct {
    udim_t tl;
    udim_t tr;
    udim_t bl;
    udim_t br;
} rect2_corners_t;

typedef struct {
    rect2_t rect;
    rect2_corners_t r;
} round_rect2_t;
#define ROUND_RECT2_UNIFORM(_x, _y, _w, _h, _r) ((round_rect2_t){ .r = { .tl = _r, .tr = _r, .bl = _r, .br = _r }, .rect = { .tl = { .x = _x, .y = _y }, .br = { .x = (_x + _w), .y = (_y + _h) }}})
#define ROUND_RECT2(_x, _y, _w, _h, _tl, _tr, _bl, _br) ((round_rect2_t){ .r = { .tl = _tl, .tr = _tr, .bl = _bl, .br = _br }, .rect = { .tl = { .x = _x, .y = _y }, .br = { .x = (_x + _w), .y = (_y + _h) }}})

typedef struct {
    pt2_t start;
    pt2_t end;
} line2_t;
#define LINE2(_x0, _y0, _x1, _y1) ((line2_t){ .start = { .x = _x0, .y = _y0 }, .end = { .x = _x1, .y = _y1 }})

typedef struct {
    pt2_t center;
    pt1_t radius;
} circle2_t;

typedef struct {
    pt2_t center;
    pt1_t radius;
} ellipse2_t;

typedef struct {
    pt2_t p0;
    pt2_t p1;
    pt2_t p2;
} triangle2_t;

typedef struct {
    pt2_t *pts;
    len_t pt_count;
} polygon2_t;

typedef struct {
    dim_t top;
    dim_t right;
    dim_t bottom;
    dim_t left;
} spacing_t; // TODO: thickness_t?

typedef nullable_int16_t nullable_pt1_t;
typedef nullable_int16_t nullable_dim_t;

typedef struct {
    bool has_value;
    pt1_t x;
    pt1_t y;
} nullable_pt2_t;

typedef struct {
    bool has_value;
    dim_t x;
    dim_t y;
} nullable_size2_t;

typedef struct {
    bool has_value;
    bounds2_t bounds;
} nullable_bounds2_t;

typedef struct {
    bool has_value;
    rect2_t rect;
} nullable_rect2_t;

pt2_t pt2(pt1_t x, pt1_t y);
bool pt2_eq(pt2_t a, pt2_t b);
pt2_t pt2_add(pt2_t a, pt2_t b);
pt2_t pt2_sub(pt2_t a, pt2_t b);
pt2_t pt2_div(pt2_t a, pt1_t b);
pt2_t pt2_mul(pt2_t a, pt1_t b);
pt2_t pt2_max(pt2_t a, pt2_t b);
pt2_t pt2_min(pt2_t a, pt2_t b);
pt2_t pt2_abs(pt2_t pt);
dim_t pt2_dist(pt2_t a, pt2_t b);
dim_t pt2_dist_sq(pt2_t a, pt2_t b);
dim_t pt2_dot(pt2_t a, pt2_t b);
dim_t pt2_cross(pt2_t a, pt2_t b);
dim_t pt2_mag(pt2_t pt);
dim_t pt2_mag_sq(pt2_t pt);
pt2_t pt2_norm(pt2_t pt);
pt2_t pt2_lerp(pt2_t a, pt2_t b, float t);
bool pt2_is_zero(pt2_t pt);
pt2_t pt2_rotate(pt2_t pt, float angle);
pt2_t pt2_rotate_90(pt2_t pt);
pt2_t pt2_rotate_180(pt2_t pt);
pt2_t pt2_rotate_270(pt2_t pt);
size2_t pt2_to_size2(pt2_t pt);




size2_t size2(dim_t width, dim_t height);
bool size2_eq(size2_t size1, size2_t size2);
size2_t size2_add(size2_t size1, size2_t size2);
size2_t size2_sub(size2_t size1, size2_t size2);
size2_t size2_div(size2_t size, pt1_t div);
size2_t size2_mul(size2_t size, pt1_t mul);
size2_t size2_max(size2_t a, size2_t b);
size2_t size2_min(size2_t a, size2_t b);
size2_t size2_abs(size2_t size);
size2_t size2_neg(size2_t size);
dim_t size2_mag(size2_t size);
dim_t size2_area(size2_t size);
dim_t size2_perimeter(size2_t size);
dim_t size2_max_dim(size2_t size);
dim_t size2_min_dim(size2_t size);
dim_t size2_aspect_ratio(size2_t size);
bool size2_is_square(size2_t size);
bool size2_is_zero(size2_t size);
pt2_t size2_to_pt2(size2_t size);


spacing_t spacing(dim_t top, dim_t right, dim_t bottom, dim_t left);
spacing_t spacing_add(spacing_t a, spacing_t b);
spacing_t spacing_div(spacing_t a, dim_t div);
spacing_t spacing_uniform(dim_t size);
spacing_t spacing_horizontal(dim_t size);
spacing_t spacing_vertical(dim_t size);
dim_t spacing_horizontal_size(spacing_t *self);
dim_t spacing_vertical_size(spacing_t *self);

rect2_t rect2(pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1);
bounds2_t rect2_to_bounds2(rect2_t *rect, anchor_t anchor);
bool rect2_contains_pt(rect2_t *rect, pt2_t pt);
// returns true if rect_b is fully 'contained' within rect_a
// this function honors the CFG_MATH2D_CONTAINS_MODE_STRICT setting
bool rect2_contains(rect2_t *rect_a, rect2_t *rect_b);
// constricts pt to fit within rect, moving the pt as necessary until it is 'contained' within the rect. 
// this function modifies pt in place and honors the CFG_MATH2D_CONTAINS_MODE_STRICT setting
void rect2_constrict_pt(rect2_t *rect, pt2_t *pt);
// constricts rect_b to fit within rect_a, truncating dimensions as necessary. this function
// modifies rect_b in place and honors the CFG_MATH2D_CONTAINS_MODE_STRICT setting
void rect2_constrict(rect2_t *rect_a, rect2_t *rect_b);
dim_t rect2_width(rect2_t *self);
dim_t rect2_height(rect2_t *self);
size2_t rect2_size(rect2_t *self);

bounds2_t bounds2(pt1_t x, pt1_t y, dim_t width, dim_t height, anchor_t anchor);
rect2_t bounds2_to_rect2(bounds2_t *bounds);
void bounds2_change_anchor(bounds2_t *bounds, anchor_t new_anchor);
pt1_t bounds2_top(bounds2_t *self);
pt1_t bounds2_bottom(bounds2_t *self);
pt1_t bounds2_left(bounds2_t *self);
pt1_t bounds2_right(bounds2_t *self);
pt2_t bounds2_center(bounds2_t *bounds);
bool bounds2_contains_pt(bounds2_t *bounds, pt2_t pt);
bool bounds2_contains(bounds2_t *bounds, bounds2_t *other);
bool bounds2_collide(bounds2_t *bounds, bounds2_t *other);
void bounds2_constrict_pt(bounds2_t *bounds, pt2_t *pt);
bounds2_t bounds2_offset(bounds2_t *bounds, pt2_t pt);
bounds2_t bounds2_expand(bounds2_t *bounds, size2_t size);
bool bounds2_is_empty(bounds2_t *bounds);

bounds2_t shape_bounds(shape_t *shape);
rect2_t shape_rect(shape_t *shape);
code_t shape_offset(shape_t *shape, pt2_t offset);
code_t shape_resize(shape_t *shape, size2_t new_size);
// WARNING: allocates
shape_t shape_clone(shape_t *shape);
// WARNING: allocates
code_t shape_copy(shape_t *dst, shape_t *src);

#endif