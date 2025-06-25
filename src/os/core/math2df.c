#include "t3/math2df.h"
#include "t3/core/mem.h"


#if OS_CAPS(CORE_MATH2DF)


vector1_t vector1_lerp(vector1_t a, vector1_t b, vector1_t t) {
    return a + t * (b - a);
}

int vector1_range_format(vector1_t value, vector1_t min, vector1_t max, range_format_style_t style, char *buf, size_t buf_len) {
    vector1_t range = max - min;
    vector1_t value_range = value - min;
    vector1_t pct = value_range / range;
    int prec_len = buf_len / 2;
    switch (style) {
        case RANGE_FORMAT_BASE_10:
            return snprintf(buf, buf_len, "%d", (int)value);
        case RANGE_FORMAT_BASE_10_PCT:
            return snprintf(buf, buf_len, "%d%%", (int)(pct * 100));
        case RANGE_FORMAT_DECIMAL:
            return snprintf(buf, buf_len, "%*.*f", prec_len, prec_len, value);
        case RANGE_FORMAT_DECIMAL_PCT:
            return snprintf(buf, buf_len, "%4.2f%%", prec_len, prec_len - 1, pct * 100);
        default:
            return 0;
    }
}



vector2_t vector2(vector1_t x, vector1_t y) {
    return (vector2_t) {
        .x = x,
        .y = y
    };
}

bool vector2_eq(vector2_t a, vector2_t b) {
    return a.x == b.x && a.y == b.y;
}

vector2_t vector2_add1(vector2_t a, vector1_t b) {
    return (vector2_t) {
        .x = a.x + b,
        .y = a.y + b
    };
}

vector2_t vector2_add2(vector2_t a, vector2_t b) {
    return (vector2_t) {
        .x = a.x + b.x,
        .y = a.y + b.y
    };
}

vector2_t vector2_sub1(vector2_t a, vector1_t b) {
    return (vector2_t) {
        .x = a.x - b,
        .y = a.y - b
    };
}

vector2_t vector2_sub2(vector2_t a, vector2_t b) {
    return (vector2_t) {
        .x = a.x - b.x,
        .y = a.y - b.y
    };
}

vector2_t vector2_scale1(vector2_t v, vector1_t s) {
    return (vector2_t) {
        .x = v.x * s,
        .y = v.y * s
    };
}

vector2_t vector2_scale2(vector2_t v, vector2_t s) {
    return (vector2_t) {
        .x = v.x * s.x,
        .y = v.y * s.y
    };
}

vector1_t vector2_dot(vector2_t a, vector2_t b) {
    return a.x * b.x + a.y * b.y;
}

vector1_t vector2_length(vector2_t v) {
    return sqrt(v.x * v.x + v.y * v.y);
}

vector2_t vector2_normalize(vector2_t v) {
    vector1_t length = vector2_length(v);
    return (vector2_t) {
        .x = v.x / length,
        .y = v.y / length
    };
}



vector2_t vector2_div1(vector2_t a, vector1_t b) {
    return (vector2_t) {
        .x = a.x / b,
        .y = a.y / b
    };
}

vector2_t vector2_div2(vector2_t a, vector2_t b) {
    return (vector2_t) {
        .x = a.x / b.x,
        .y = a.y / b.y
    };
}

vector2_t vector2_mul1(vector2_t a, vector1_t b) {
    return (vector2_t) {
        .x = a.x * b,
        .y = a.y * b
    };
}

vector2_t vector2_mul2(vector2_t a, vector2_t b) {
    return (vector2_t) {
        .x = a.x * b.x,
        .y = a.y * b.y
    };
}

vector2_t vector2_max(vector2_t a, vector2_t b) {
    return (vector2_t) {
        .x = fmax(a.x, b.x),
        .y = fmax(a.y, b.y)
    };
}

vector2_t vector2_min(vector2_t a, vector2_t b) {
    return (vector2_t) {
        .x = fmin(a.x, b.x),
        .y = fmin(a.y, b.y)
    };
}

vector2_t vector2_abs(vector2_t vec) {
    return (vector2_t) {
        .x = fabs(vec.x),
        .y = fabs(vec.y)
    };
}

vector1_t vector2_cross(vector2_t a, vector2_t b) {
    return a.x * b.y - a.y * b.x;
}

vector1_t vector2_mag(vector2_t vec) {
    return vector2_length(vec);
}

vector1_t vector2_mag_sq(vector2_t vec) {
    return vec.x * vec.x + vec.y * vec.y;
}

vector2_t vector2_norm(vector2_t vec) {
    return vector2_normalize(vec);
}

bool vector2_is_zero(vector2_t vec) {
    return vec.x == 0 && vec.y == 0;
}

vector2_t vector2_rotate_90(vector2_t vec) {
    return (vector2_t) {
        .x = -vec.y,
        .y = vec.x
    };
}

vector2_t vector2_rotate_180(vector2_t vec) {
    return (vector2_t) {
        .x = -vec.x,
        .y = -vec.y
    };
}

vector2_t vector2_rotate_270(vector2_t vec) {
    return (vector2_t) {
        .x = vec.y,
        .y = -vec.x
    };
}

int vector2_range_format(vector2_t value, vector2_t min, vector2_t max, range_format_style_t style, char *buf, size_t buf_len) {
    vector2_t range = vector2_sub2(max, min);
    vector2_t value_range = vector2_sub2(value, min);
    vector2_t pct = vector2_div2(value_range, range);
    switch (style) {
        case RANGE_FORMAT_BASE_10:
            return snprintf(buf, buf_len, "(%f, %f)", value.x, value.y);
        case RANGE_FORMAT_BASE_10_PCT:
            return snprintf(buf, buf_len, "(%f%%, %f%%)", pct.x * 100, pct.y * 100);
        case RANGE_FORMAT_DECIMAL:
            return snprintf(buf, buf_len, "(%d, %d)", (int)value.x, (int)value.y);
        case RANGE_FORMAT_DECIMAL_PCT:
            return snprintf(buf, buf_len, "(%d%%, %d%%)", (int)(pct.x * 100), (int)(pct.y * 100));
        default:
            return 0;
    }
}

vector2_t vector2_rotate(vector2_t v, vector1_t angle) {
    vector1_t cos_angle = cos(angle);
    vector1_t sin_angle = sin(angle);
    return (vector2_t) {
        .x = v.x * cos_angle - v.y * sin_angle,
        .y = v.x * sin_angle + v.y * cos_angle
    };
}

vector2_t vector2_reflect(vector2_t v, vector2_t normal) {
    vector1_t dot_product = vector2_dot(v, normal);
    return (vector2_t) {
        .x = v.x - 2 * dot_product * normal.x,
        .y = v.y - 2 * dot_product * normal.y
    };
}

vector2_t vector2_project(vector2_t v, vector2_t onto) {
    vector1_t dot_product = vector2_dot(v, onto);
    vector1_t onto_length_squared = vector2_dot(onto, onto);
    vector1_t scale = dot_product / onto_length_squared;
    return vector2_scale1(onto, scale);
}

vector2_t vector2_lerp(vector2_t a, vector2_t b, vector1_t t) {
    return (vector2_t) {
        .x = a.x + t * (b.x - a.x),
        .y = a.y + t * (b.y - a.y)
    };
}

vector2_t vector2_perpendicular(vector2_t v) {
    return (vector2_t) {
        .x = -v.y,
        .y = v.x
    };
}

vector1_t vector2_angle_between(vector2_t a, vector2_t b) {
    vector1_t dot_product = vector2_dot(a, b);
    vector1_t lengths_product = vector2_length(a) * vector2_length(b);
    return acos(dot_product / lengths_product);
}






/********* RECT2F *********/
// TODO: what is the anchor point of bounds? top-left? center? needs to be configurable??
bounds2f_t rectf_to_boundsf(rect2f_t *rect) {
    return (bounds2f_t){
        .anchor = ANCHOR_TOP_LEFT,
        .pos = {
            .x = rect->tl.x,
            .y = rect->tl.y,
        },
        .size = {
            .x = rect2f_width(rect),
            .y = rect2f_height(rect)
        }
    };
}

bool rect2f_contains_pt(rect2f_t *rect, vector2_t pt) {
    return 
        pt.x > rect->tl.x &&
        pt.x < rect->br.x &&
        pt.y > rect->tl.y &&
        pt.y < rect->br.y;
}

void rect2f_constrict_pt(rect2f_t *rect, vector2_t *pt) {
    if (pt->x < rect->tl.x) {
        pt->x = rect->tl.x;
    } else if (pt->x > rect->br.x) {
        pt->x = rect->br.x;
    }
    if (pt->y < rect->tl.y) {
        pt->y = rect->tl.y; 
    } else if (pt->y > rect->br.y) {
        pt->y = rect->br.y;
    }
}

vector1_t rect2f_width(rect2f_t *self) {
    return self->br.x - self->tl.x;
}

vector1_t rect2f_height(rect2f_t *self) {
    return self->br.y - self->tl.y;
}







/********* BOUNDS2F *********/
bool bounds2f_eq(bounds2f_t a, bounds2f_t b) {
    return a.pos.x == b.pos.x && a.pos.y == b.pos.y && a.size.x == b.size.x && a.size.y == b.size.y;
}

bounds2f_t bounds2f_add(bounds2f_t a, bounds2f_t b) {
    return (bounds2f_t) {
        .pos = vector2_add2(a.pos, b.pos),
        .size = vector2_add2(a.size, b.size)
    };
}

bounds2f_t bounds2f_sub(bounds2f_t a, bounds2f_t b) {
    return (bounds2f_t) {
        .pos = vector2_sub2(a.pos, b.pos),
        .size = vector2_sub2(a.size, b.size)
    };
}

bounds2f_t bounds2f_div(bounds2f_t a, vector1_t b) {
    return (bounds2f_t) {
        .pos = vector2_div1(a.pos, b),
        .size = vector2_div1(a.size, b)
    };
}

bounds2f_t bounds2f_mul(bounds2f_t a, vector1_t b) {
    return (bounds2f_t) {
        .pos = vector2_mul1(a.pos, b),
        .size = vector2_mul1(a.size, b)
    };
}

bounds2f_t bounds2f_max(bounds2f_t a, bounds2f_t b) {
    return (bounds2f_t) {
        .pos = vector2_max(a.pos, b.pos),
        .size = vector2_max(a.size, b.size)
    };
}

bounds2f_t bounds2f_min(bounds2f_t a, bounds2f_t b) {
    return (bounds2f_t) {
        .pos = vector2_min(a.pos, b.pos),
        .size = vector2_min(a.size, b.size)
    };
}

bounds2f_t bounds2f_abs(bounds2f_t bounds) {
    return (bounds2f_t) {
        .pos = vector2_abs(bounds.pos),
        .size = vector2_abs(bounds.size)
    };
}

vector1_t bounds2f_area(bounds2f_t bounds) {
    return bounds.size.x * bounds.size.y;
}

vector1_t bounds2f_perimeter(bounds2f_t bounds) {
    return 2 * (bounds.size.x + bounds.size.y);
}

vector1_t bounds2f_aspect_ratio(bounds2f_t bounds) {
    return bounds.size.x / bounds.size.y;
}

vector2_t bounds2f_center(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 2,
        .y = bounds.pos.y + bounds.size.y / 2
    };
}

vector2_t bounds2f_tl(bounds2f_t bounds) {
    return bounds.pos;
}

vector2_t bounds2f_tr(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x,
        .y = bounds.pos.y
    };
}

vector2_t bounds2f_bl(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x,
        .y = bounds.pos.y + bounds.size.y
    };
}

vector2_t bounds2f_br(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x,
        .y = bounds.pos.y + bounds.size.y
    };
}

vector2_t bounds2f_size(bounds2f_t bounds) {
    return bounds.size;
}

vector2_t bounds2f_half_size(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.size.x / 2,
        .y = bounds.size.y / 2
    };
}

vector2_t bounds2f_half_center(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 4,
        .y = bounds.pos.y + bounds.size.y / 4
    };
}

vector2_t bounds2f_half_tl(bounds2f_t bounds) {
    return bounds.pos;
}

vector2_t bounds2f_half_tr(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 2,
        .y = bounds.pos.y
    };
}

vector2_t bounds2f_half_bl(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x,
        .y = bounds.pos.y + bounds.size.y / 2
    };
}

vector2_t bounds2f_half_br(bounds2f_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 2,
        .y = bounds.pos.y + bounds.size.y / 2
    };
}

bounds2f_t bounds2f_offset(bounds2f_t bounds, vector2_t vec) {
    return (bounds2f_t) {
        .pos = vector2_add2(bounds.pos, vec),
        .size = bounds.size
    };
}

bounds2f_t bounds2f_expand(bounds2f_t bounds, vector2_t size) {
    return (bounds2f_t) {
        .pos = bounds.pos,
        .size = vector2_add2(bounds.size, size)
    };
}

bool bounds2f_contains_pt(bounds2f_t bounds, vector2_t pt) {
    return pt.x >= bounds.pos.x && pt.x <= bounds.pos.x + bounds.size.x &&
        pt.y >= bounds.pos.y && pt.y <= bounds.pos.y + bounds.size.y;
}

bool bounds2f_collide(bounds2f_t bounds, bounds2f_t other) {
    return bounds.pos.x < other.pos.x + other.size.x &&
        bounds.pos.x + bounds.size.x > other.pos.x &&
        bounds.pos.y < other.pos.y + other.size.y &&
        bounds.pos.y + bounds.size.y > other.pos.y;
}

void bounds2f_constrict_pt(bounds2f_t *bounds, vector2_t *pt) {
    if (pt->x < bounds->pos.x) pt->x = bounds->pos.x;
    if (pt->x > bounds->pos.x + bounds->size.x) pt->x = bounds->pos.x + bounds->size.x;
    if (pt->y < bounds->pos.y) pt->y = bounds->pos.y;
    if (pt->y > bounds->pos.y + bounds->size.y) pt->y = bounds->pos.y + bounds->size.y;
}

bounds2f_t bounds2f_constrict(bounds2f_t bounds, bounds2f_t other) {
    vector2_t new_pos = {
        .x = fmax(bounds.pos.x, other.pos.x),
        .y = fmax(bounds.pos.y, other.pos.y)
    };
    vector2_t new_size = {
        .x = fmin(bounds.pos.x + bounds.size.x, other.pos.x + other.size.x) - new_pos.x,
        .y = fmin(bounds.pos.y + bounds.size.y, other.pos.y + other.size.y) - new_pos.y
    };
    return (bounds2f_t) {
        .pos = new_pos,
        .size = new_size
    };
}

rect2f_t bounds2f_to_rect2f(bounds2f_t *bounds) {
    vector2_t size = vector2_div1(bounds->size, 2);

    switch (bounds->anchor) {
        case ANCHOR_TOP_LEFT:
            return (rect2f_t){
                .tl = bounds->pos,
                .br = vector2_add2(bounds->pos, size)
            };
        case ANCHOR_TOP_CENTER:
            return (rect2f_t){
                .tl = {
                    .x = bounds->pos.x - size.x,
                    .y = bounds->pos.y
                },
                .br = {
                    .x = bounds->pos.x + size.x,
                    .y = bounds->pos.y + size.y
                }
            };
        case ANCHOR_TOP_RIGHT:
            return (rect2f_t){
                .tl = {
                    .x = bounds->pos.x - size.x * 2,
                    .y = bounds->pos.y
                },
                .br = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y + size.y
                }
            };
        case ANCHOR_MIDDLE_LEFT:
            return (rect2f_t){
                .tl = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y - size.y
                },
                .br = {
                    .x = bounds->pos.x + size.x,
                    .y = bounds->pos.y + size.y
                }
            };
        case ANCHOR_MIDDLE_CENTER:
            return (rect2f_t){
                .tl = vector2_sub2(bounds->pos, size),
                .br = vector2_add2(bounds->pos, size)
            };
        case ANCHOR_MIDDLE_RIGHT:
            return (rect2f_t){
                .tl = {
                    .x = bounds->pos.x - size.x,
                    .y = bounds->pos.y - size.y
                },
                .br = {
                    .x = bounds->pos.x + size.x,
                    .y = bounds->pos.y + size.y
                }
            };
        case ANCHOR_BOTTOM_LEFT:
            return (rect2f_t){
                .tl = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y - size.y * 2
                },
                .br = {
                    .x = bounds->pos.x + size.x,
                    .y = bounds->pos.y
                }
            };
        case ANCHOR_BOTTOM_CENTER:
            return (rect2f_t){
                .tl = {
                    .x = bounds->pos.x - size.x,
                    .y = bounds->pos.y - size.y * 2
                },
                .br = {
                    .x = bounds->pos.x + size.x,
                    .y = bounds->pos.y
                }
            };
        case ANCHOR_BOTTOM_RIGHT:
            return (rect2f_t){
                .tl = {
                    .x = bounds->pos.x - size.x * 2,
                    .y = bounds->pos.y - size.y * 2
                },
                .br = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y
                }
            };
        default:
            error(CODE_UNIMPLEMENTED, "bounds2_to_rect2: unimplemented anchor_t: %u", bounds->anchor);
            return (rect2f_t){ {0, 0}, {0, 0} };
    }
}






//======== SHAPE ========//
bounds2f_t shapef_bounds(shape_t *shape) {
    // TODO: verify all of these are correct
    if (shape->data == NULL) {
        return (bounds2f_t){
            .pos = { 0, 0 },
            .size = { 0, 0 }
        };
    }
    
    switch (shape->type) {
        case SHAPE_RECT:
            return rectf_to_boundsf((rect2f_t *)shape->data);
        case SHAPE_ROUND_RECT:
            return rectf_to_boundsf(&((round_rect2f_t *)shape->data)->rect);
        case SHAPE_CIRCLE:
            circle2f_t *circle = (circle2f_t *)shape->data;
            return (bounds2f_t){
                .pos = circle->center,
                .size = VECTOR2(circle->radius * 2, circle->radius * 2)
            };
        case SHAPE_TRIANGLE:
            triangle2f_t *triangle = (triangle2f_t *)shape->data;
            vector2_t ttl = {
                .x = min16(triangle->p0.x, min16(triangle->p1.x, triangle->p2.x)),
                .y = min16(triangle->p0.y, min16(triangle->p1.y, triangle->p2.y))
            };
            vector2_t tbr = {
                .x = max16(triangle->p0.x, max16(triangle->p1.x, triangle->p2.x)),
                .y = max16(triangle->p0.y, max16(triangle->p1.y, triangle->p2.y))
            };
            return (bounds2f_t){
                .pos = vector2_div1(vector2_add2(ttl, tbr), 2),
                .size = vector2_sub2(tbr, ttl)
            };
        case SHAPE_LINE:
            line2f_t *line = (line2f_t *)shape->data;
            return (bounds2f_t){
                .pos = vector2_div1(vector2_add2(line->start, line->end), 2),
                .size = vector2_sub2(line->end, line->start)
            };
        case SHAPE_POLYGON:
            polygon2f_t *polygon = (polygon2f_t *)shape->data;
            vector2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            vector2_t pbr = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = min16(ptl.x, polygon->pts[i].x);
                ptl.y = min16(ptl.y, polygon->pts[i].y);
                pbr.x = max16(pbr.x, polygon->pts[i].x);
                pbr.y = max16(pbr.y, polygon->pts[i].y);
            }
            return (bounds2f_t){
                .pos = vector2_div1(vector2_add2(ptl, pbr), 2),
                .size = vector2_sub2(pbr, ptl)
            };
        case SHAPE_SQUARE:
            square2f_t *square = (square2f_t *)shape->data;
            return (bounds2f_t){
                .pos = square->center,
                .size = VECTOR2(square->size, square->size)
            };
        case SHAPE_BOUNDS:
            return *(bounds2f_t *)shape->data;
        default:
            error(CODE_UNIMPLEMENTED, "shape_bounds: unimplemented shape_type: %u", shape->type);
            return (bounds2f_t){ {0, 0}, {0, 0}, ANCHOR_TOP_LEFT };
    }
}

rect2f_t shapef_rect(shape_t *shape) {
    bounds2f_t bounds = shapef_bounds(shape);
    return bounds2f_to_rect2f(&bounds);
}

shape_t shapef_clone(shape_t *shape) {
    shape_t copy = { .type = shape->type };
    
    switch (shape->type){
        case SHAPE_CIRCLE:
            copy.data = mem->alloc(sizeof(circle2f_t));
            *(circle2f_t *)copy.data = *(circle2f_t *)shape->data;
            break;
        case SHAPE_BOUNDS:
            copy.data = mem->alloc(sizeof(bounds2f_t));
            *(bounds2f_t *)copy.data = *(bounds2f_t *)shape->data;
            break;
        case SHAPE_LINE:
            copy.data = mem->alloc(sizeof(line2f_t));
            *(line2f_t *)copy.data = *(line2f_t *)shape->data;
            break;
        case SHAPE_POLYGON:
            copy.data = mem->alloc(sizeof(polygon2f_t));
            *(polygon2f_t *)copy.data = *(polygon2f_t *)shape->data;
            break;
        case SHAPE_RECT:
            copy.data = mem->alloc(sizeof(rect2f_t));
            *(rect2f_t *)copy.data = *(rect2f_t *)shape->data;
            break;
        case SHAPE_ROUND_RECT:
            copy.data = mem->alloc(sizeof(round_rect2f_t));
            *(round_rect2f_t *)copy.data = *(round_rect2f_t *)shape->data;
            break;
        case SHAPE_SQUARE:
            copy.data = mem->alloc(sizeof(square2f_t));
            *(square2f_t *)copy.data = *(square2f_t *)shape->data;
            break;
        case SHAPE_TRIANGLE:
            copy.data = mem->alloc(sizeof(triangle2f_t));
            *(triangle2f_t *)copy.data = *(triangle2f_t *)shape->data;
            break;
        default:
            error(CODE_UNIMPLEMENTED, "shape_clone: unimplemented shape_type: %u", shape->type);
    }

    return copy;
}

code_t shapef_copy(shape_t *dst, shape_t *src) {
    validatec(dst != NULL, CODE_NULL_REF);
    validatec(src != NULL, CODE_NULL_REF);
    shape_t clone = shapef_clone(src);
    dst->type = src->type;
    dst->precision = src->precision;
    dst->data = clone.data;
    return CODE_SUCCESS;
}

code_t shapef_offset(shape_t *shape, vector2_t offset) {
    switch (shape->type) {
        case SHAPE_RECT:
            rect2f_t *rect = (rect2f_t *)shape->data;
            rect->tl = vector2_add2(rect->tl, offset);
            rect->br = vector2_add2(rect->br, offset);
            break;
        case SHAPE_ROUND_RECT:
            round_rect2f_t *rrect = (round_rect2f_t *)shape->data;
            rrect->rect.tl = vector2_add2(rrect->rect.tl, offset);
            rrect->rect.br = vector2_add2(rrect->rect.br, offset);
            break;
        case SHAPE_CIRCLE:
            circle2f_t *circle = (circle2f_t *)shape->data;
            circle->center = vector2_add2(circle->center, offset);
            break;
        case SHAPE_TRIANGLE:
            triangle2f_t *triangle = (triangle2f_t *)shape->data;
            triangle->p0 = vector2_add2(triangle->p0, offset);
            triangle->p1 = vector2_add2(triangle->p1, offset);
            triangle->p2 = vector2_add2(triangle->p2, offset);
            break;
        case SHAPE_LINE:
            line2f_t *line = (line2f_t *)shape->data;
            line->start = vector2_add2(line->start, offset);
            line->end = vector2_add2(line->end, offset);
            break;
        case SHAPE_POLYGON:
            polygon2f_t *polygon = (polygon2f_t *)shape->data;
            for (int i = 0; i < polygon->pt_count; i++) {
                polygon->pts[i] = vector2_add2(polygon->pts[i], offset);
            }
            break;
        case SHAPE_SQUARE:
            square2f_t *square = (square2f_t *)shape->data;
            square->center = vector2_add2(square->center, offset);
            break;
        case SHAPE_BOUNDS:
            bounds2f_t *bounds = (bounds2f_t *)shape->data;
            bounds->pos = vector2_add2(bounds->pos, offset);
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_offset: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}

code_t shapef_resize(shape_t *shape, vector2_t new_size) {
    if (shape->precision != SHAPE_PRECISION_FLOAT32) {
        return error(CODE_INVALID_ARGS, "shapef_resize: only float32 precision is supported, must call appropriate shape resize for precision: %u", shape->precision);
    }

    switch (shape->type) {
        case SHAPE_RECT:
            rect2f_t *rect = (rect2f_t *)shape->data;
            rect->br = (vector2_t){
                .x = rect->tl.x + new_size.x,
                .y = rect->tl.y + new_size.y
            };
            break;
        case SHAPE_ROUND_RECT:
            round_rect2f_t *rrect = (round_rect2f_t *)shape->data;
            rrect->rect.br = (vector2_t){
                .x = rrect->rect.tl.x + new_size.x,
                .y = rrect->rect.tl.y + new_size.y
            };
            break;
        case SHAPE_CIRCLE:
            circle2f_t *circle = (circle2f_t *)shape->data;
            circle->radius = max16(new_size.x, new_size.y) / 2;
            break;
        case SHAPE_TRIANGLE:
            //TODO: resize triangle
            // triangle2_t *triangle = (triangle2_t *)shape->data;
            // vector2_t ttl = {
            //     .x = min16(triangle->p0.x, min16(triangle->p1.x, triangle->p2.x)),
            //     .y = min16(triangle->p0.y, min16(triangle->p1.y, triangle->p2.y))
            // };
            // vector2_t tbr = {
            //     .x = max16(triangle->p0.x, max16(triangle->p1.x, triangle->p2.x)),
            //     .y = max16(triangle->p0.y, max16(triangle->p1.y, triangle->p2.y))
            // };

            return error(CODE_UNIMPLEMENTED, "shapef_resize: unimplemented shape_type: %u", shape->type);
            break;
        case SHAPE_LINE:
            line2f_t *line = (line2f_t *)shape->data;
            // rect2_t temp_rect = rect2(line->start.x, line->start.y, line->end.x, line->end.y);
            shape_t rect_shape = {
                .data = &rect,
                .type = SHAPE_RECT
            };

            shapef_resize(&rect_shape, new_size);

            line->start = rect->tl;
            line->end = rect->br;
            break;
        case SHAPE_POLYGON:
            polygon2f_t *polygon = (polygon2f_t *)shape->data;
            vector2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            vector2_t pbr = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = min16(ptl.x, polygon->pts[i].x);
                ptl.y = min16(ptl.y, polygon->pts[i].y);
                pbr.x = max16(pbr.x, polygon->pts[i].x);
                pbr.y = max16(pbr.y, polygon->pts[i].y);
            }
            //TODO: resize triangle
            break;
        case SHAPE_SQUARE:
            square2f_t *square = (square2f_t *)shape->data;
            square->size = vector2_mag(new_size);
            break;
        case SHAPE_BOUNDS:
            bounds2f_t *bounds = (bounds2f_t *)shape->data;
            bounds->size = new_size;
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_bounds: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}

#endif