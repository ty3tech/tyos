#include "t3/math2d.h"



// POINT2D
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



// SIZE2D
size2_t size2_div(size2_t size, pt1_t div) {
    return (size2_t) {
        .width = size.width / div,
        .height = size.height / div
    };
}



// RECT
rect2_t rect2(pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1) {
    return (rect2_t){
        .tl = { x0, y0 },
        .br = {x1, y1}
    };
}

bounds2_t rect_to_bounds(rect2_t *rect) {
    pt2_t size = pt2_add(rect->tl, rect->br);

    return (bounds2_t){
        .pos = {
            .x = rect->tl.x + (size.x / 2),
            .y = rect->tl.y + (size.y / 2)
        },
        .size = {
            .width = size.x,
            .height = size.y
        }
    };
}

bool rect_contains_pt(rect2_t *rect, pt2_t pt) {
    return 
        pt.x > rect->tl.x &&
        pt.x < rect->br.x &&
        pt.y > rect->tl.y &&
        pt.y < rect->br.y;
}

void rect_constrict_pt(rect2_t *rect, pt2_t *pt) {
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

dim_t rect_width(rect2_t *self) {
    return self->br.x - self->tl.x;
}

dim_t rect_height(rect2_t *self) {
    return self->br.y - self->tl.y;
}



// BOUNDS
rect2_t bounds_to_rect(bounds2_t *bounds) {
    size2_t size = size2_div(bounds->size, 2);

    return (rect2_t){
        .tl = {
            .x = bounds->pos.x - size.width,
            .y = bounds->pos.y - size.height
        },
        .br = {
            .x = bounds->pos.x + size.width,
            .y = bounds->pos.y + size.height
        }
    };
}

bool bounds_contains_pt(bounds2_t *bounds, pt2_t pt) {
    rect2_t rect = bounds_to_rect(bounds);
    return rect_contains_pt(&rect, pt);
}

bool bounds_collide(bounds2_t *bounds, bounds2_t *other) {
    rect2_t rect = bounds_to_rect(other);

    return bounds_contains_pt(bounds, rect.tl) ||
        bounds_contains_pt(bounds, rect.br);
}

void bounds_constrict_pt(bounds2_t *bounds, pt2_t *pt) {
    rect2_t rect = bounds_to_rect(bounds);
    rect_constrict_pt(&rect, pt);
}
