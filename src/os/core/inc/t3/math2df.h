#pragma once

#include "t3/core.h"
#include "t3/math.h"


#if OS_CAPS_AND(CORE_MATH2DF)

typedef float vector1_t;

typedef struct {
    vector1_t x;
    vector1_t y;
} vector2_t;

typedef struct {
    vector2_t pos;
    vector2_t size;
} boundsf_t;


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

boundsf_t boundsf(vector2_t pos, vector2_t size);
bool boundsf_eq(boundsf_t a, boundsf_t b);
boundsf_t boundsf_add(boundsf_t a, boundsf_t b);
boundsf_t boundsf_sub(boundsf_t a, boundsf_t b);
boundsf_t boundsf_div(boundsf_t a, vector1_t b);
boundsf_t boundsf_mul(boundsf_t a, vector1_t b);
boundsf_t boundsf_max(boundsf_t a, boundsf_t b);
boundsf_t boundsf_min(boundsf_t a, boundsf_t b);
boundsf_t boundsf_abs(boundsf_t bounds);
vector1_t boundsf_area(boundsf_t bounds);
vector1_t boundsf_perimeter(boundsf_t bounds);
vector1_t boundsf_aspect_ratio(boundsf_t bounds);
vector2_t boundsf_center(boundsf_t bounds);
vector2_t boundsf_tl(boundsf_t bounds);
vector2_t boundsf_tr(boundsf_t bounds);
vector2_t boundsf_bl(boundsf_t bounds);
vector2_t boundsf_br(boundsf_t bounds);
vector2_t boundsf_size(boundsf_t bounds);
vector2_t boundsf_half_size(boundsf_t bounds);
vector2_t boundsf_half_center(boundsf_t bounds);
vector2_t boundsf_half_tl(boundsf_t bounds);
vector2_t boundsf_half_tr(boundsf_t bounds);
vector2_t boundsf_half_bl(boundsf_t bounds);
vector2_t boundsf_half_br(boundsf_t bounds);
boundsf_t boundsf_offset(boundsf_t bounds, vector2_t vec);
boundsf_t boundsf_expand(boundsf_t bounds, vector2_t size);
bool boundsf_contains_pt(boundsf_t bounds, vector2_t pt);
bool boundsf_collide(boundsf_t bounds, boundsf_t other);
void boundsf_constrict_pt(boundsf_t *bounds, vector2_t *pt);
boundsf_t boundsf_constrict(boundsf_t bounds, boundsf_t other);

#endif