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




// RECT
bounds_t rect_to_bounds(rect_t *rect) {
    pt2_t size = pt2_add(rect->tl, rect->br);

    return (bounds_t){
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

bool rect_contains_pt(rect_t *rect, pt2_t pt) {
    return 
        pt.x > rect->tl.x &&
        pt.x < rect->br.x &&
        pt.y > rect->tl.y &&
        pt.y < rect->br.y;
}

void rect_constrict_pt(rect_t *rect, pt2_t *pt) {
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

dim_t rect_width(rect_t *self) {
    return self->br.x - self->tl.x;
}

dim_t rect_height(rect_t *self) {
    return self->br.y - self->tl.y;
}



// BOUNDS
rect_t bounds_to_rect(bounds_t *bounds) {
    pt2_t size = pt2_div(bounds->pos, 2);

    return (rect_t){
        .tl = {
            .x = bounds->pos.x - size.x,
            .y = bounds->pos.y - size.y
        },
        .br = {
            .x = bounds->pos.x + size.x,
            .y = bounds->pos.y + size.y
        }
    };
}

bool bounds_contains_pt(bounds_t *bounds, pt2_t pt) {
    rect_t rect = bounds_to_rect(bounds);
    return rect_contains_pt(&rect, pt);
}

bool bounds_collide(bounds_t *bounds, bounds_t *other) {
    rect_t rect = bounds_to_rect(other);

    return bounds_contains_pt(bounds, rect.tl) ||
        bounds_contains_pt(bounds, rect.br);
}

void bounds_constrict_pt(bounds_t *bounds, pt2_t *pt) {
    rect_t rect = bounds_to_rect(bounds);
    rect_constrict_pt(&rect, pt);
}
