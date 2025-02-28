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
            return snprintf(buf, buf_len, "%4.4f%%", prec_len, prec_len - 1, pct * 100);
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








boundsf_t boundsf(vector2_t pos, vector2_t size) {
    return (boundsf_t) {
        .pos = pos,
        .size = size
    };
}

bool boundsf_eq(boundsf_t a, boundsf_t b) {
    return a.pos.x == b.pos.x && a.pos.y == b.pos.y && a.size.x == b.size.x && a.size.y == b.size.y;
}

boundsf_t boundsf_add(boundsf_t a, boundsf_t b) {
    return (boundsf_t) {
        .pos = vector2_add2(a.pos, b.pos),
        .size = vector2_add2(a.size, b.size)
    };
}

boundsf_t boundsf_sub(boundsf_t a, boundsf_t b) {
    return (boundsf_t) {
        .pos = vector2_sub2(a.pos, b.pos),
        .size = vector2_sub2(a.size, b.size)
    };
}

boundsf_t boundsf_div(boundsf_t a, vector1_t b) {
    return (boundsf_t) {
        .pos = vector2_div1(a.pos, b),
        .size = vector2_div1(a.size, b)
    };
}

boundsf_t boundsf_mul(boundsf_t a, vector1_t b) {
    return (boundsf_t) {
        .pos = vector2_mul1(a.pos, b),
        .size = vector2_mul1(a.size, b)
    };
}

boundsf_t boundsf_max(boundsf_t a, boundsf_t b) {
    return (boundsf_t) {
        .pos = vector2_max(a.pos, b.pos),
        .size = vector2_max(a.size, b.size)
    };
}

boundsf_t boundsf_min(boundsf_t a, boundsf_t b) {
    return (boundsf_t) {
        .pos = vector2_min(a.pos, b.pos),
        .size = vector2_min(a.size, b.size)
    };
}

boundsf_t boundsf_abs(boundsf_t bounds) {
    return (boundsf_t) {
        .pos = vector2_abs(bounds.pos),
        .size = vector2_abs(bounds.size)
    };
}

vector1_t boundsf_area(boundsf_t bounds) {
    return bounds.size.x * bounds.size.y;
}

vector1_t boundsf_perimeter(boundsf_t bounds) {
    return 2 * (bounds.size.x + bounds.size.y);
}

vector1_t boundsf_aspect_ratio(boundsf_t bounds) {
    return bounds.size.x / bounds.size.y;
}

vector2_t boundsf_center(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 2,
        .y = bounds.pos.y + bounds.size.y / 2
    };
}

vector2_t boundsf_tl(boundsf_t bounds) {
    return bounds.pos;
}

vector2_t boundsf_tr(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x,
        .y = bounds.pos.y
    };
}

vector2_t boundsf_bl(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x,
        .y = bounds.pos.y + bounds.size.y
    };
}

vector2_t boundsf_br(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x,
        .y = bounds.pos.y + bounds.size.y
    };
}

vector2_t boundsf_size(boundsf_t bounds) {
    return bounds.size;
}

vector2_t boundsf_half_size(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.size.x / 2,
        .y = bounds.size.y / 2
    };
}

vector2_t boundsf_half_center(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 4,
        .y = bounds.pos.y + bounds.size.y / 4
    };
}

vector2_t boundsf_half_tl(boundsf_t bounds) {
    return bounds.pos;
}

vector2_t boundsf_half_tr(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 2,
        .y = bounds.pos.y
    };
}

vector2_t boundsf_half_bl(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x,
        .y = bounds.pos.y + bounds.size.y / 2
    };
}

vector2_t boundsf_half_br(boundsf_t bounds) {
    return (vector2_t) {
        .x = bounds.pos.x + bounds.size.x / 2,
        .y = bounds.pos.y + bounds.size.y / 2
    };
}

boundsf_t boundsf_offset(boundsf_t bounds, vector2_t vec) {
    return (boundsf_t) {
        .pos = vector2_add2(bounds.pos, vec),
        .size = bounds.size
    };
}

boundsf_t boundsf_expand(boundsf_t bounds, vector2_t size) {
    return (boundsf_t) {
        .pos = bounds.pos,
        .size = vector2_add2(bounds.size, size)
    };
}

bool boundsf_contains_pt(boundsf_t bounds, vector2_t pt) {
    return pt.x >= bounds.pos.x && pt.x <= bounds.pos.x + bounds.size.x &&
        pt.y >= bounds.pos.y && pt.y <= bounds.pos.y + bounds.size.y;
}

bool boundsf_collide(boundsf_t bounds, boundsf_t other) {
    return bounds.pos.x < other.pos.x + other.size.x &&
        bounds.pos.x + bounds.size.x > other.pos.x &&
        bounds.pos.y < other.pos.y + other.size.y &&
        bounds.pos.y + bounds.size.y > other.pos.y;
}

void boundsf_constrict_pt(boundsf_t *bounds, vector2_t *pt) {
    if (pt->x < bounds->pos.x) pt->x = bounds->pos.x;
    if (pt->x > bounds->pos.x + bounds->size.x) pt->x = bounds->pos.x + bounds->size.x;
    if (pt->y < bounds->pos.y) pt->y = bounds->pos.y;
    if (pt->y > bounds->pos.y + bounds->size.y) pt->y = bounds->pos.y + bounds->size.y;
}

boundsf_t boundsf_constrict(boundsf_t bounds, boundsf_t other) {
    vector2_t new_pos = {
        .x = fmax(bounds.pos.x, other.pos.x),
        .y = fmax(bounds.pos.y, other.pos.y)
    };
    vector2_t new_size = {
        .x = fmin(bounds.pos.x + bounds.size.x, other.pos.x + other.size.x) - new_pos.x,
        .y = fmin(bounds.pos.y + bounds.size.y, other.pos.y + other.size.y) - new_pos.y
    };
    return (boundsf_t) {
        .pos = new_pos,
        .size = new_size
    };
}

#endif