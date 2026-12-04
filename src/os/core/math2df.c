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
    return sqrtf(v.x * v.x + v.y * v.y);
}

vector2_t vector2_normalize(vector2_t v) {
    vector1_t length = vector2_length(v);
    if (length == 0) {
        return (vector2_t){0, 0};
    }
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
bounds2f_t rect2f_to_bounds2f(rect2f_t *rect) {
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



#endif