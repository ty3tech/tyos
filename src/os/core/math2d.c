#include "t3/math2d.h"
#include "t3/core/mem.h"



#if OS_CAPS(CORE_MATH2D)

// POINT2D
pt2_t pt2(pt1_t x, pt1_t y) {
    return (pt2_t){
        .x = x,
        .y = y
    };
}

bool pt2_eq(pt2_t a, pt2_t b) {
    return a.x == b.x && a.y == b.y;
}


pt2_t pt2_add(pt2_t a, pt2_t b) {
    return (pt2_t){
        .x = a.x + b.x,
        .y = a.y + b.y
    };
}

pt2_t pt2_sub(pt2_t a, pt2_t b) {
    return (pt2_t){
        .x = a.x - b.x,
        .y = a.y - b.y
    };
}

pt2_t pt2_div(pt2_t a, pt1_t b) {
    return (pt2_t){
        .x = a.x / b,
        .y = a.y / b
    };
}

pt2_t pt2_mul(pt2_t a, pt1_t b) {
    return (pt2_t){
        .x = a.x * b,
        .y = a.y * b
    };
}

pt2_t pt2_max(pt2_t a, pt2_t b) {
    return (pt2_t){
        .x = max16(a.x, b.x),
        .y = max16(a.y, b.y)
    };
}

pt2_t pt2_min(pt2_t a, pt2_t b) {
    return (pt2_t){
        .x = min16(a.x, b.x),
        .y = min16(a.y, b.y)
    };
}

pt2_t pt2_abs(pt2_t pt) {
    return (pt2_t){
        .x = abs16(pt.x),
        .y = abs16(pt.y)
    };
}

dim_t pt2_dist(pt2_t a, pt2_t b) {
    pt2_t diff = pt2_sub(a, b);
    return sqrt(diff.x * diff.x + diff.y * diff.y);
}

dim_t pt2_dist_sq(pt2_t a, pt2_t b) {
    pt2_t diff = pt2_sub(a, b);
    return diff.x * diff.x + diff.y * diff.y;
}

dim_t pt2_dot(pt2_t a, pt2_t b) {
    return a.x * b.x + a.y * b.y;
}

dim_t pt2_cross(pt2_t a, pt2_t b) {
    return a.x * b.y - a.y * b.x;
}

dim_t pt2_mag(pt2_t pt) {
    return sqrt(pt.x * pt.x + pt.y * pt.y);
}

dim_t pt2_mag_sq(pt2_t pt) {
    return pt.x * pt.x + pt.y * pt.y;
}

pt2_t pt2_norm(pt2_t pt) {
    dim_t mag = pt2_mag(pt);
    return (pt2_t){
        .x = pt.x / mag,
        .y = pt.y / mag
    };
}

pt2_t pt2_lerp(pt2_t a, pt2_t b, float t) {
    return (pt2_t){
        .x = a.x + (b.x - a.x) * t,
        .y = a.y + (b.y - a.y) * t
    };
}

bool pt2_is_zero(pt2_t pt) {
    return pt.x == 0 && pt.y == 0;
}

pt2_t pt2_rotate(pt2_t pt, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    return (pt2_t){
        .x = pt.x * c - pt.y * s,
        .y = pt.x * s + pt.y * c
    };
}

pt2_t pt2_rotate_90(pt2_t pt) {
    return (pt2_t){
        .x = -pt.y,
        .y = pt.x
    };
}

pt2_t pt2_rotate_180(pt2_t pt) {
    return (pt2_t){
        .x = -pt.x,
        .y = -pt.y
    };
}

pt2_t pt2_rotate_270(pt2_t pt) {
    return (pt2_t){
        .x = pt.y,
        .y = -pt.x
    };
}

size2_t pt2_to_size2(pt2_t pt) {
    return (size2_t){
        .width = pt.x,
        .height = pt.y
    };
}



// SIZE2D
size2_t size2(dim_t width, dim_t height) {
    return (size2_t){
        .width = width,
        .height = height
    };
}

bool size2_eq(size2_t size1, size2_t size2) {
    return size1.width == size2.width && size1.height == size2.height;
}

size2_t size2_add(size2_t size1, size2_t size2) {
    return (size2_t){
        .height = size1.height + size2.height,
        .width = size1.width + size2.width
    };
}

size2_t size2_sub(size2_t size1, size2_t size2) {
    return (size2_t){
        .height = size1.height - size2.height,
        .width = size1.width - size2.width
    };
}

size2_t size2_div(size2_t size, pt1_t div) {
    return (size2_t) {
        .width = size.width / div,
        .height = size.height / div
    };
}

size2_t size2_mul(size2_t size, pt1_t mul) {
    return (size2_t) {
        .width = size.width * mul,
        .height = size.height * mul
    };
}

size2_t size2_max(size2_t a, size2_t b) {
    return (size2_t){
        .width = max16(a.width, b.width),
        .height = max16(a.height, b.height)
    };
}

size2_t size2_min(size2_t a, size2_t b) {
    return (size2_t){
        .width = min16(a.width, b.width),
        .height = min16(a.height, b.height)
    };
}

size2_t size2_abs(size2_t size) {
    return (size2_t){
        .width = abs16(size.width),
        .height = abs16(size.height)
    };
}

size2_t size2_neg(size2_t size) {
    return (size2_t){
        .width = -size.width,
        .height = -size.height
    };
}

dim_t size2_mag(size2_t size) {
    return sqrt(size.width * size.width + size.height * size.height);
}

dim_t size2_area(size2_t size) {
    return size.width * size.height;
}

dim_t size2_perimeter(size2_t size) {
    return (size.width + size.height) * 2;
}

dim_t size2_max_dim(size2_t size) {
    return max16(size.width, size.height);
}

dim_t size2_min_dim(size2_t size) {
    return min16(size.width, size.height);
}

dim_t size2_aspect_ratio(size2_t size) {
    return size.width / size.height;
}

bool size2_is_square(size2_t size) {
    return size.width == size.height;
}

bool size2_is_zero(size2_t size) {
    return size.width == 0 && size.height == 0;
}

pt2_t size2_to_pt2(size2_t size) {
    return (pt2_t){
        .x = size.width,
        .y = size.height
    };
}



//======== SPACING ========//
spacing_t spacing(dim_t top, dim_t right, dim_t bottom, dim_t left) {
    return (spacing_t){
        .top = top,
        .right = right,
        .bottom = bottom,
        .left = left
    };
}

spacing_t spacing_add(spacing_t a, spacing_t b) {
    return (spacing_t){
        .top = a.top + b.top,
        .right = a.right + b.right,
        .bottom = a.bottom + b.bottom,
        .left = a.left + b.left
    };
}

spacing_t spacing_div(spacing_t a, dim_t div) {
    return (spacing_t){
        .top = a.top / div,
        .right = a.right / div,
        .bottom = a.bottom / div,
        .left = a.left / div
    };
}

spacing_t spacing_uniform(dim_t size) {
    return (spacing_t){
        .top = size,
        .right = size,
        .bottom = size,
        .left = size
    }; 
}

spacing_t spacing_horizontal(dim_t size) {
    return (spacing_t){
        .top = 0,
        .right = size,
        .bottom = 0,
        .left = size
    };
}

spacing_t spacing_vertical(dim_t size) {
    return (spacing_t){
        .top = size,
        .right = 0,
        .bottom = size,
        .left = 0
    };
}

dim_t spacing_horizontal_size(spacing_t *self) {
    return self->left + self->right;
}

dim_t spacing_vertical_size(spacing_t *self) {
    return self->top + self->bottom;
}


// TODO: should these methods all contain the dimensional number? i.e. rect2_to_bounds_2?


// RECT
rect2_t rect2(pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1) {
    return (rect2_t){
        .tl = { x0, y0 },
        .br = {x1, y1}
    };
}

// TODO: what is the anchor point of bounds? top-left? center? needs to be configurable??
bounds2_t rect2_to_bounds2(rect2_t *rect, anchor_t anchor) {
    bounds2_t b = (bounds2_t){
        .anchor = ANCHOR_TOP_LEFT,
        .pos = {
            .x = rect->tl.x,
            .y = rect->tl.y,
        },
        .size = {
            .width = rect2_width(rect),
            .height = rect2_height(rect)
        }
    };
    if (anchor != b.anchor) {
        bounds2_change_anchor(&b, anchor);
    }
    return b;
}

// TODO: should 'contains' functions consider an exact fit a match? e.g. a rect x=0,y=0,w=50,h=30 'contains' a second rect of x=0,y=0,w=50,h=30
// or does the second rect need to be strictly inside the first? e.g. x=1,y=1,w=48,h=48
bool rect2_contains_pt(rect2_t *rect, pt2_t pt) {
#if CFG_MATH2D_CONTAINS_MODE_STRICT
    return 
        pt.x > rect->tl.x &&
        pt.x < rect->br.x &&
        pt.y > rect->tl.y &&
        pt.y < rect->br.y;
#else
    return 
        pt.x >= rect->tl.x &&
        pt.x <= rect->br.x &&
        pt.y >= rect->tl.y &&
        pt.y <= rect->br.y;
#endif
}

bool rect2_contains(rect2_t *self, rect2_t *other) {
    return rect2_contains_pt(self, other->tl) && rect2_contains_pt(self, other->br);
}

void rect2_constrict_pt(rect2_t *rect, pt2_t *pt) {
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

void rect2_constrict(rect2_t *rect, rect2_t *other) {
    rect2_constrict_pt(rect, &other->tl);
    rect2_constrict_pt(rect, &other->br);
}

dim_t rect2_width(rect2_t *self) {
    return self->br.x - self->tl.x;
}

dim_t rect2_height(rect2_t *self) {
    return self->br.y - self->tl.y;
}

size2_t rect2_size(rect2_t *self) {
    return (size2_t){
        .width = rect2_width(self),
        .height = rect2_height(self)
    };
}



// BOUNDS
bounds2_t bounds2(pt1_t x, pt1_t y, dim_t width, dim_t height, anchor_t anchor) {
    return (bounds2_t){
        .pos = { x, y },
        .size = { width, height },
        .anchor = anchor
    };
}

pt1_t bounds2_top(bounds2_t *self) {
    return self->pos.y;
}

pt1_t bounds2_right(bounds2_t *self) {
    return self->pos.x + self->size.width;
}

pt1_t bounds2_bottom(bounds2_t *self) {
    return self->pos.y + self->size.height;
}

pt1_t bounds2_left(bounds2_t *self) {
    return self->pos.x;
}

pt2_t bounds2_center(bounds2_t *bounds) {
    return (pt2_t) {
        .x = bounds->pos.x + bounds->size.width / 2,
        .y = bounds->pos.y + bounds->size.height / 2
    };
}

rect2_t bounds2_to_rect2(bounds2_t *bounds) {
    pt2_t half = size2_to_pt2(size2_div(bounds->size, 2));
    pt2_t whole = size2_to_pt2(bounds->size);

    switch (bounds->anchor) {
        case ANCHOR_TOP_LEFT:
            return (rect2_t){
                .tl = bounds->pos,
                .br = pt2_add(bounds->pos, whole)
            };
        case ANCHOR_TOP_CENTER:
            return (rect2_t){
                .tl = {
                    .x = bounds->pos.x - half.x,
                    .y = bounds->pos.y
                },
                .br = {
                    .x = bounds->pos.x + half.x,
                    .y = bounds->pos.y + half.y
                }
            };
        case ANCHOR_TOP_RIGHT:
            return (rect2_t){
                .tl = {
                    .x = bounds->pos.x - whole.x,
                    .y = bounds->pos.y
                },
                .br = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y + half.y
                }
            };
        case ANCHOR_MIDDLE_LEFT:
            return (rect2_t){
                .tl = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y - half.y
                },
                .br = {
                    .x = bounds->pos.x + whole.x,
                    .y = bounds->pos.y + half.y
                }
            };
        case ANCHOR_MIDDLE_CENTER:
            return (rect2_t){
                .tl = pt2_sub(bounds->pos, half),
                .br = pt2_add(bounds->pos, half)
            };
        case ANCHOR_MIDDLE_RIGHT:
            return (rect2_t){
                .tl = {
                    .x = bounds->pos.x - half.x,
                    .y = bounds->pos.y - half.y
                },
                .br = {
                    .x = bounds->pos.x + half.x,
                    .y = bounds->pos.y + half.y
                }
            };
        case ANCHOR_BOTTOM_LEFT:
            return (rect2_t){
                .tl = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y - whole.y
                },
                .br = {
                    .x = bounds->pos.x + half.x,
                    .y = bounds->pos.y
                }
            };
        case ANCHOR_BOTTOM_CENTER:
            return (rect2_t){
                .tl = {
                    .x = bounds->pos.x - half.x,
                    .y = bounds->pos.y - whole.y
                },
                .br = {
                    .x = bounds->pos.x + half.x,
                    .y = bounds->pos.y
                }
            };
        case ANCHOR_BOTTOM_RIGHT:
            return (rect2_t){
                .tl = {
                    .x = bounds->pos.x - whole.x * 2,
                    .y = bounds->pos.y - whole.y * 2
                },
                .br = {
                    .x = bounds->pos.x,
                    .y = bounds->pos.y
                }
            };
        default:
            error(CODE_UNIMPLEMENTED, "bounds2_to_rect2: unimplemented anchor_t: %u", bounds->anchor);
            return (rect2_t){ {0, 0}, {0, 0} };
    }
}

void bounds2_change_anchor(bounds2_t *bounds, anchor_t new_anchor) {
    anchor_t prev_anchor = bounds->anchor;
    if (prev_anchor == new_anchor) return;

    pt2_t half = size2_to_pt2(size2_div(bounds->size, 2));
    pt2_t whole = size2_to_pt2(bounds->size);

    switch (new_anchor) {
        case ANCHOR_TOP_LEFT:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    break;
                case ANCHOR_TOP_CENTER:
                    bounds->pos.x += half.x;
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += whole.x;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    bounds->pos = pt2_sub(bounds->pos, half);
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;
        case ANCHOR_TOP_CENTER:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    break;
                case ANCHOR_TOP_CENTER:
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += whole.x;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    bounds->pos = pt2_sub(bounds->pos, half);
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;
        case ANCHOR_TOP_RIGHT:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    break;
                case ANCHOR_TOP_CENTER:
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += whole.x;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    bounds->pos = pt2_sub(bounds->pos, half);
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;
        case ANCHOR_MIDDLE_LEFT:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    break;
                case ANCHOR_TOP_CENTER:
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += whole.x;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    bounds->pos = pt2_sub(bounds->pos, half);
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;
        case ANCHOR_MIDDLE_CENTER:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_CENTER:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;
        case ANCHOR_MIDDLE_RIGHT:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_CENTER:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;

        case ANCHOR_BOTTOM_LEFT:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_CENTER:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;

        case ANCHOR_BOTTOM_CENTER:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_CENTER:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;
        case ANCHOR_BOTTOM_RIGHT:
            switch (prev_anchor) {
                case ANCHOR_TOP_LEFT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_CENTER:
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_TOP_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_MIDDLE_LEFT:
                    break;
                case ANCHOR_MIDDLE_CENTER:
                    break;
                case ANCHOR_MIDDLE_RIGHT:
                    bounds->pos.x += half.x;
                    bounds->pos.y -= half.y;
                    break;
                case ANCHOR_BOTTOM_LEFT:
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_CENTER:
                    bounds->pos.x += half.x;
                    bounds->pos.y += whole.y;
                    break;
                case ANCHOR_BOTTOM_RIGHT:
                    bounds->pos.x += whole.x;
                    bounds->pos.y += whole.y;
                    break;
            }
            break;
        case ANCHOR_FILL:
            error(CODE_UNIMPLEMENTED, "bounds2_change_anchor: cannot change to ANCHOR_FILL");
            break;
        default:
            error(CODE_UNIMPLEMENTED, "bounds2_change_anchor: unimplemented or invalid anchor_t: %u", bounds->anchor);
    }
}

bool bounds2_contains_pt(bounds2_t *bounds, pt2_t pt) {
    rect2_t rect = bounds2_to_rect2(bounds);
    return rect2_contains_pt(&rect, pt);
}

bool bounds2_contains(bounds2_t *self, bounds2_t *other) {
    if (self == NULL || other == NULL) {
        return false;
    }

    rect2_t rect = bounds2_to_rect2(self);
    rect2_t other_rect = bounds2_to_rect2(other);

    return rect2_contains(&rect, &other_rect);
}

bool bounds2_collide(bounds2_t *bounds, bounds2_t *other) {
    rect2_t rect = bounds2_to_rect2(other);

    return bounds2_contains_pt(bounds, rect.tl) ||
        bounds2_contains_pt(bounds, rect.br);
}

void bounds2_constrict_pt(bounds2_t *bounds, pt2_t *pt) {
    rect2_t rect = bounds2_to_rect2(bounds);
    rect2_constrict_pt(&rect, pt);
}

// TODO: take into account anchor?
bounds2_t bounds2_offset(bounds2_t *bounds, pt2_t pt) {
    return (bounds2_t){
        .pos = pt2_add(bounds->pos, pt),
        .size = bounds->size
    };
}

bounds2_t bounds2_expand(bounds2_t *bounds, size2_t size) {
    return (bounds2_t){
        .pos = pt2_sub(bounds->pos, size2_to_pt2(size)),
        .size = size2_add(bounds->size, size)
    };
}

bool bounds2_is_empty(bounds2_t *bounds) {
    return bounds->size.width <= 0 || bounds->size.height <= 0;
}

size2_t bounds2_size(bounds2_t *bounds) {
    return (size2_t){
        .width = bounds->size.width,
        .height = bounds->size.height
    };
}




//======== SHAPE ========//
static code_t __validate_shape(shape_t *shape) {
    validate(shape != NULL);
    if (shape->precision != SHAPE_PRECISION_INT16) {
        return error(CODE_INVALID_ARGS, "shape_resize: only int16 precision is supported, must call appropriate shape resize for precision: %u", shape->precision);
    }
    return CODE_SUCCESS;
}

bounds2_t shape_bounds(shape_t *shape) {
    if (__validate_shape(shape) < CODE_SUCCESS) {
        return (bounds2_t){ 0 };
    }

    // TODO: verify all of these are correct
    if (shape->data == NULL) {
        return (bounds2_t){
            .pos = { 0, 0 },
            .size = { 0, 0 }
        };
    }
    
    switch (shape->type) {
        case SHAPE_RECT:
            return rect2_to_bounds2((rect2_t *)shape->data, ANCHOR_TOP_LEFT);
        case SHAPE_ROUND_RECT:
            return rect2_to_bounds2(&((round_rect2_t *)shape->data)->rect, ANCHOR_TOP_LEFT);
        case SHAPE_CIRCLE:
            circle2_t *circle = (circle2_t *)shape->data;
            return (bounds2_t){
                .pos = circle->center,
                .size = size2(circle->radius * 2, circle->radius * 2)
            };
        case SHAPE_TRIANGLE:
            triangle2_t *triangle = (triangle2_t *)shape->data;
            pt2_t ttl = {
                .x = min16(triangle->p0.x, min16(triangle->p1.x, triangle->p2.x)),
                .y = min16(triangle->p0.y, min16(triangle->p1.y, triangle->p2.y))
            };
            pt2_t tbr = {
                .x = max16(triangle->p0.x, max16(triangle->p1.x, triangle->p2.x)),
                .y = max16(triangle->p0.y, max16(triangle->p1.y, triangle->p2.y))
            };
            return (bounds2_t){
                .pos = pt2_div(pt2_add(ttl, tbr), 2),
                .size = pt2_to_size2(pt2_sub(tbr, ttl))
            };
        case SHAPE_LINE:
            line2_t *line = (line2_t *)shape->data;
            return (bounds2_t){
                .pos = pt2_div(pt2_add(line->start, line->end), 2),
                .size = pt2_to_size2(pt2_sub(line->end, line->start))
            };
        case SHAPE_POLYGON:
            polygon2_t *polygon = (polygon2_t *)shape->data;
            pt2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            pt2_t pbr = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = min16(ptl.x, polygon->pts[i].x);
                ptl.y = min16(ptl.y, polygon->pts[i].y);
                pbr.x = max16(pbr.x, polygon->pts[i].x);
                pbr.y = max16(pbr.y, polygon->pts[i].y);
            }
            return (bounds2_t){
                .pos = pt2_div(pt2_add(ptl, pbr), 2),
                .size = pt2_to_size2(pt2_sub(pbr, ptl))
            };
        case SHAPE_SQUARE:
            square2_t *square = (square2_t *)shape->data;
            return (bounds2_t){
                .pos = square->center,
                .size = size2(square->size, square->size)
            };
        case SHAPE_BOUNDS:
            return *(bounds2_t *)shape->data;
        default:
            error(CODE_UNIMPLEMENTED, "shape_bounds: unimplemented shape_type: %u", shape->type);
            return (bounds2_t){ {0, 0}, {0, 0}, ANCHOR_TOP_LEFT };
    }
}

rect2_t shape_rect(shape_t *shape) {
    if (__validate_shape(shape) < CODE_SUCCESS) {
        return (rect2_t){ 0 };
    }

    bounds2_t bounds = shape_bounds(shape);
    return bounds2_to_rect2(&bounds);
}

shape_t shape_clone(shape_t *shape) {
    if (__validate_shape(shape) < CODE_SUCCESS) {
        return (shape_t){ 0 };
    }

    shape_t copy = { 
        .type = shape->type,
        .precision = shape->precision
    };
    
    switch (shape->type){
        case SHAPE_CIRCLE:
            copy.data = mem->alloc(sizeof(circle2_t));
            *(circle2_t *)copy.data = *(circle2_t *)shape->data;
            break;
        case SHAPE_BOUNDS:
            copy.data = mem->alloc(sizeof(bounds2_t));
            *(bounds2_t *)copy.data = *(bounds2_t *)shape->data;
            break;
        case SHAPE_LINE:
            copy.data = mem->alloc(sizeof(line2_t));
            *(line2_t *)copy.data = *(line2_t *)shape->data;
            break;
        case SHAPE_POLYGON:
            copy.data = mem->alloc(sizeof(polygon2_t));
            *(polygon2_t *)copy.data = *(polygon2_t *)shape->data;
            break;
        case SHAPE_RECT:
            copy.data = mem->alloc(sizeof(rect2_t));
            *(rect2_t *)copy.data = *(rect2_t *)shape->data;
            break;
        case SHAPE_ROUND_RECT:
            copy.data = mem->alloc(sizeof(round_rect2_t));
            *(round_rect2_t *)copy.data = *(round_rect2_t *)shape->data;
            break;
        case SHAPE_SQUARE:
            copy.data = mem->alloc(sizeof(square2_t));
            *(square2_t *)copy.data = *(square2_t *)shape->data;
            break;
        case SHAPE_TRIANGLE:
            copy.data = mem->alloc(sizeof(triangle2_t));
            *(triangle2_t *)copy.data = *(triangle2_t *)shape->data;
            break;
        default:
            error(CODE_UNIMPLEMENTED, "shape_clone: unimplemented shape_type: %u", shape->type);
    }

    return copy;
}

code_t shape_copy(shape_t *dst, shape_t *src) {
    try_fail(__validate_shape(src));

    validatec(dst != NULL, CODE_NULL_REF);
    validatec(src != NULL, CODE_NULL_REF);
    shape_t clone = shape_clone(src);
    dst->type = src->type;
    dst->data = clone.data;
    dst->precision = src->precision;
    return CODE_SUCCESS;
}

code_t shape_offset(shape_t *shape, pt2_t offset) {
    try_fail(__validate_shape(shape));

    switch (shape->type) {
        case SHAPE_RECT:
            rect2_t *rect = (rect2_t *)shape->data;
            rect->tl = pt2_add(rect->tl, offset);
            rect->br = pt2_add(rect->br, offset);
            break;
        case SHAPE_ROUND_RECT:
            round_rect2_t *rrect = (round_rect2_t *)shape->data;
            rrect->rect.tl = pt2_add(rrect->rect.tl, offset);
            rrect->rect.br = pt2_add(rrect->rect.br, offset);
            break;
        case SHAPE_CIRCLE:
            circle2_t *circle = (circle2_t *)shape->data;
            circle->center = pt2_add(circle->center, offset);
            break;
        case SHAPE_TRIANGLE:
            triangle2_t *triangle = (triangle2_t *)shape->data;
            triangle->p0 = pt2_add(triangle->p0, offset);
            triangle->p1 = pt2_add(triangle->p1, offset);
            triangle->p2 = pt2_add(triangle->p2, offset);
            break;
        case SHAPE_LINE:
            line2_t *line = (line2_t *)shape->data;
            line->start = pt2_add(line->start, offset);
            line->end = pt2_add(line->end, offset);
            break;
        case SHAPE_POLYGON:
            polygon2_t *polygon = (polygon2_t *)shape->data;
            for (int i = 0; i < polygon->pt_count; i++) {
                polygon->pts[i] = pt2_add(polygon->pts[i], offset);
            }
            break;
        case SHAPE_SQUARE:
            square2_t *square = (square2_t *)shape->data;
            square->center = pt2_add(square->center, offset);
            break;
        case SHAPE_BOUNDS:
            bounds2_t *bounds = (bounds2_t *)shape->data;
            bounds->pos = pt2_add(bounds->pos, offset);
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_offset: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}

code_t shape_resize(shape_t *shape, size2_t new_size) {
    try_fail(__validate_shape(shape));
    
    switch (shape->type) {
        case SHAPE_RECT:
            rect2_t *rect = (rect2_t *)shape->data;
            rect->br = (pt2_t){
                .x = rect->tl.x + new_size.width,
                .y = rect->tl.y + new_size.height
            };
            break;
        case SHAPE_ROUND_RECT:
            round_rect2_t *rrect = (round_rect2_t *)shape->data;
            rrect->rect.br = (pt2_t){
                .x = rrect->rect.tl.x + new_size.width,
                .y = rrect->rect.tl.y + new_size.height
            };
            break;
        case SHAPE_CIRCLE:
            circle2_t *circle = (circle2_t *)shape->data;
            circle->radius = max16(new_size.width, new_size.height) / 2;
            break;
        case SHAPE_TRIANGLE:
            //TODO: resize triangle
            // triangle2_t *triangle = (triangle2_t *)shape->data;
            // pt2_t ttl = {
            //     .x = min16(triangle->p0.x, min16(triangle->p1.x, triangle->p2.x)),
            //     .y = min16(triangle->p0.y, min16(triangle->p1.y, triangle->p2.y))
            // };
            // pt2_t tbr = {
            //     .x = max16(triangle->p0.x, max16(triangle->p1.x, triangle->p2.x)),
            //     .y = max16(triangle->p0.y, max16(triangle->p1.y, triangle->p2.y))
            // };
            return error(CODE_UNIMPLEMENTED, "shape_resize: unimplemented shape_type: %u", shape->type);
            break;
        case SHAPE_LINE:
            line2_t *line = (line2_t *)shape->data;
            // rect2_t temp_rect = rect2(line->start.x, line->start.y, line->end.x, line->end.y);
            shape_t rect_shape = {
                .data = &rect,
                .type = SHAPE_RECT
            };

            shape_resize(&rect_shape, new_size);

            line->start = rect->tl;
            line->end = rect->br;
            break;
        case SHAPE_POLYGON:
            polygon2_t *polygon = (polygon2_t *)shape->data;
            pt2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            pt2_t pbr = {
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
            square2_t *square = (square2_t *)shape->data;
            square->size = size2_mag(new_size);
            break;
        case SHAPE_BOUNDS:
            bounds2_t *bounds = (bounds2_t *)shape->data;
            bounds->size = new_size;
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_bounds: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}

#endif