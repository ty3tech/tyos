// Floating-point variants of the canvas drawing functions (the canvas_*f functions).
//
// Each one converts its float arguments to canvas pixels and calls the integer function
// of the same name, so there is one implementation of every shape. How the conversion
// works depends on the canvas's mode (canvas_set_fmode):
//
//   CANVASF_MODE_REL  the arguments are fractions of the surface. 0.0 is the left or top
//                     edge and 1.0 is the right or bottom edge. The same call draws the
//                     same picture on any size of display.
//   CANVASF_MODE_ABS  the arguments are pixels, rounded to the nearest one.
//
// The rules in relative mode:
//   - x positions and widths scale with the surface's width, y positions and heights with
//     its height. So a "square" of w = h = 0.5 is only square on a square surface.
//   - a radius, and a square2f_t's size, scale with the shorter side, so circles stay
//     round and r = 0.5 is the largest circle that fits.
//   - 1.0 is the edge itself, one pixel past the last one. A rect at x = 0.5 with
//     w = 0.5 ends exactly at the right edge. A single point at 1.0 is off the surface.
//   - a width is worked out as "right edge minus left edge" after rounding each edge,
//     not by rounding the width itself. Rects that share an edge in float coordinates
//     share it in pixels too, with no gap and no overlap.
//   - thickness is always in pixels.
//   - values outside 0.0 to 1.0 are allowed and are clipped by the integer functions.
//   - angles are not scaled.

#include "t3/gui/canvas.h"


#if OS_CAPS_AND(GUI_CANVAS, CORE_MATH2DF)

// polygons up to this many points are converted on the stack, longer ones on the heap
#define CANVASF_STACK_PTS 16


void canvas_set_fmode(canvas_t *self, canvasf_mode_t mode) {
    self->fmode = mode;
}

canvasf_mode_t canvas_get_fmode(canvas_t *self) {
    return self->fmode;
}


//**** conversion ****//

static pt1_t __round(float v) {
    return (pt1_t)roundf(v);
}

pt1_t canvas_xf_to_px(canvas_t *self, pt1f_t x) {
    if (self->fmode == CANVASF_MODE_REL && self->surface != NULL) {
        return self->surface->rect.tl.x + __round(x * (float)rect2_width(&self->surface->rect));
    }
    return __round(x);
}

pt1_t canvas_yf_to_px(canvas_t *self, pt1f_t y) {
    if (self->fmode == CANVASF_MODE_REL && self->surface != NULL) {
        return self->surface->rect.tl.y + __round(y * (float)rect2_height(&self->surface->rect));
    }
    return __round(y);
}

dim_t canvas_rf_to_px(canvas_t *self, dimf_t r) {
    if (self->fmode == CANVASF_MODE_REL && self->surface != NULL) {
        dim_t w = rect2_width(&self->surface->rect);
        dim_t h = rect2_height(&self->surface->rect);
        return __round(r * (float)(w < h ? w : h));
    }
    return __round(r);
}

pt2_t canvas_ptf_to_px(canvas_t *self, pt2f_t pt) {
    return (pt2_t){ .x = canvas_xf_to_px(self, pt.x), .y = canvas_yf_to_px(self, pt.y) };
}

// a width or height, from the two edges it lies between. see the note at the top.
static dim_t __wf(canvas_t *self, pt1f_t x, dimf_t w) {
    return canvas_xf_to_px(self, x + w) - canvas_xf_to_px(self, x);
}

static dim_t __hf(canvas_t *self, pt1f_t y, dimf_t h) {
    return canvas_yf_to_px(self, y + h) - canvas_yf_to_px(self, y);
}

static pt2_t __vec_to_px(canvas_t *self, vector2_t v) {
    return (pt2_t){ .x = canvas_xf_to_px(self, v.x), .y = canvas_yf_to_px(self, v.y) };
}

// converts point_count float points for a polygon call. *out is `stack` when they fit in
// it, otherwise heap memory that the caller frees (when *out != stack).
static bool __pts_to_px(canvas_t *self, pt2f_t *points, dim_t point_count, pt2_t *stack, pt2_t **out) {
    if (points == NULL || point_count <= 0) {
        return false;
    }

    pt2_t *px = stack;
    if (point_count > CANVASF_STACK_PTS) {
        px = MALLOC(sizeof(pt2_t) * point_count);
        if (px == NULL) {
            error(CODE_ALLOC_FAIL, "canvas: no memory to convert %d polygon points", (int)point_count);
            return false;
        }
    }

    for (dim_t i = 0; i < point_count; i++) {
        px[i] = canvas_ptf_to_px(self, points[i]);
    }

    *out = px;
    return true;
}


//**** primitives ****//

void canvas_draw_pxf(canvas_t *self, pt1f_t x, pt1f_t y, color_t color) {
    canvas_draw_px(self, canvas_xf_to_px(self, x), canvas_yf_to_px(self, y), color);
}

void canvas_draw_circlef(canvas_t *self, pt1f_t x0, pt1f_t y0, dimf_t r, color_t color, dim_t thickness) {
    canvas_draw_circle(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0), canvas_rf_to_px(self, r), color, thickness);
}

void canvas_draw_linef(canvas_t *self, pt1f_t x0, pt1f_t y0, pt1f_t x1, pt1f_t y1, color_t color, dim_t thickness) {
    canvas_draw_line(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0),
        canvas_xf_to_px(self, x1), canvas_yf_to_px(self, y1), color, thickness);
}

void canvas_draw_hlinef(canvas_t *self, pt1f_t x, pt1f_t y, dimf_t w, color_t color, dim_t thickness) {
    canvas_draw_hline(self, canvas_xf_to_px(self, x), canvas_yf_to_px(self, y), __wf(self, x, w), color, thickness);
}

void canvas_draw_vlinef(canvas_t *self, pt1f_t x, pt1f_t y, dimf_t h, color_t color, dim_t thickness) {
    canvas_draw_vline(self, canvas_xf_to_px(self, x), canvas_yf_to_px(self, y), __hf(self, y, h), color, thickness);
}

void canvas_draw_rectf(canvas_t *self, pt1f_t x, pt1f_t y, dimf_t w, dimf_t h, color_t color, dim_t thickness) {
    canvas_draw_rect(self, canvas_xf_to_px(self, x), canvas_yf_to_px(self, y), __wf(self, x, w), __hf(self, y, h), color, thickness);
}

void canvas_draw_round_rectf(canvas_t *self, pt1f_t x, pt1f_t y, dimf_t w, dimf_t h, dimf_t r, color_t color, dim_t thickness) {
    canvas_draw_round_rect(self, canvas_xf_to_px(self, x), canvas_yf_to_px(self, y), __wf(self, x, w), __hf(self, y, h),
        canvas_rf_to_px(self, r), color, thickness);
}

void canvas_draw_trianglef(canvas_t *self, pt1f_t x0, pt1f_t y0, pt1f_t x1, pt1f_t y1, pt1f_t x2, pt1f_t y2, color_t color, dim_t thickness) {
    canvas_draw_triangle(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0),
        canvas_xf_to_px(self, x1), canvas_yf_to_px(self, y1),
        canvas_xf_to_px(self, x2), canvas_yf_to_px(self, y2), color, thickness);
}

void canvas_draw_polygonf(canvas_t *self, pt2f_t *points, dim_t point_count, color_t color, dim_t thickness) {
    pt2_t stack[CANVASF_STACK_PTS];
    pt2_t *px = NULL;
    if (!__pts_to_px(self, points, point_count, stack, &px)) return;

    canvas_draw_polygon(self, px, point_count, color, thickness);

    if (px != stack) FREE(px);
}

void canvas_draw_polylinef(canvas_t *self, pt2f_t *points, dim_t point_count, color_t color, dim_t thickness) {
    pt2_t stack[CANVASF_STACK_PTS];
    pt2_t *px = NULL;
    if (!__pts_to_px(self, points, point_count, stack, &px)) return;

    canvas_draw_polyline(self, px, point_count, color, thickness);

    if (px != stack) FREE(px);
}

void canvas_draw_arcf(canvas_t *self, pt1f_t x0, pt1f_t y0, dimf_t r, float start_angle, float end_angle, color_t color, dim_t thickness) {
    canvas_draw_arc(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0), canvas_rf_to_px(self, r),
        start_angle, end_angle, color, thickness);
}

void canvas_draw_curvef(canvas_t *self, pt2f_t begin, pt2f_t ctrl0, pt2f_t ctrl1, pt2f_t end, color_t color, dim_t thickness) {
    canvas_draw_curve(self, canvas_ptf_to_px(self, begin), canvas_ptf_to_px(self, ctrl0),
        canvas_ptf_to_px(self, ctrl1), canvas_ptf_to_px(self, end), color, thickness);
}

void canvas_fill_rectf(canvas_t *self, pt1f_t x, pt1f_t y, dimf_t w, dimf_t h, color_t color) {
    canvas_fill_rect(self, canvas_xf_to_px(self, x), canvas_yf_to_px(self, y), __wf(self, x, w), __hf(self, y, h), color);
}

void canvas_fill_circlef(canvas_t *self, pt1f_t x0, pt1f_t y0, dimf_t r, color_t color) {
    canvas_fill_circle(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0), canvas_rf_to_px(self, r), color);
}

// an ellipse's radii scale like any other width and height: rx with the surface's width,
// ry with its height. rx = ry = 0.5 at the centre is the ellipse that fills the surface.
// (a circle's single radius scales with the shorter side instead, to stay round.)
void canvas_draw_ellipsef(canvas_t *self, pt1f_t x0, pt1f_t y0, dimf_t rx, dimf_t ry, color_t color, dim_t thickness) {
    canvas_draw_ellipse(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0), __wf(self, x0, rx), __hf(self, y0, ry), color, thickness);
}

void canvas_fill_ellipsef(canvas_t *self, pt1f_t x0, pt1f_t y0, dimf_t rx, dimf_t ry, color_t color) {
    canvas_fill_ellipse(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0), __wf(self, x0, rx), __hf(self, y0, ry), color);
}

void canvas_fill_round_rectf(canvas_t *self, pt1f_t x, pt1f_t y, dimf_t w, dimf_t h, dimf_t r, color_t color) {
    canvas_fill_round_rect(self, canvas_xf_to_px(self, x), canvas_yf_to_px(self, y), __wf(self, x, w), __hf(self, y, h),
        canvas_rf_to_px(self, r), color);
}

void canvas_fill_trianglef(canvas_t *self, pt1f_t x0, pt1f_t y0, pt1f_t x1, pt1f_t y1, pt1f_t x2, pt1f_t y2, color_t color) {
    canvas_fill_triangle(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0),
        canvas_xf_to_px(self, x1), canvas_yf_to_px(self, y1),
        canvas_xf_to_px(self, x2), canvas_yf_to_px(self, y2), color);
}

void canvas_fill_arcf(canvas_t *self, pt1f_t x0, pt1f_t y0, dimf_t r, float start_angle, float end_angle, color_t color) {
    canvas_fill_arc(self, canvas_xf_to_px(self, x0), canvas_yf_to_px(self, y0), canvas_rf_to_px(self, r),
        start_angle, end_angle, color);
}

void canvas_fill_polygonf(canvas_t *self, pt2f_t *points, dim_t point_count, color_t color) {
    pt2_t stack[CANVASF_STACK_PTS];
    pt2_t *px = NULL;
    if (!__pts_to_px(self, points, point_count, stack, &px)) return;

    canvas_fill_polygon(self, px, point_count, color);

    if (px != stack) FREE(px);
}


//**** shape structs ****//
// each converts a float shape (math2df.h) to the integer shape (math2d.h) and draws that

static rect2_t __rectf_to_px(canvas_t *self, rect2f_t *rect) {
    return (rect2_t){ .tl = __vec_to_px(self, rect->tl), .br = __vec_to_px(self, rect->br) };
}

// a square keeps its sides equal in pixels: its size scales with the shorter side
static rect2_t __squaref_to_px(canvas_t *self, square2f_t *square) {
    pt2_t center = __vec_to_px(self, square->center);
    dim_t size = canvas_rf_to_px(self, square->size);
    pt1_t x = center.x - (size / 2);
    pt1_t y = center.y - (size / 2);
    return (rect2_t){ .tl = { .x = x, .y = y }, .br = { .x = x + size, .y = y + size } };
}

static rect2_t __boundsf_to_px(canvas_t *self, bounds2f_t *bounds) {
    return (rect2_t){
        .tl = __vec_to_px(self, bounds->pos),
        .br = __vec_to_px(self, vector2_add2(bounds->pos, bounds->size)),
    };
}

void canvas_draw_line_shapef(canvas_t *self, line2f_t *line, color_t color, dim_t thickness) {
    pt2_t start = __vec_to_px(self, line->start);
    pt2_t end = __vec_to_px(self, line->end);
    canvas_draw_line(self, start.x, start.y, end.x, end.y, color, thickness);
}

void canvas_draw_rect_shapef(canvas_t *self, rect2f_t *rect, color_t color, dim_t thickness) {
    rect2_t px = __rectf_to_px(self, rect);
    canvas_draw_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px), color, thickness);
}

void canvas_draw_square_shapef(canvas_t *self, square2f_t *square, color_t color, dim_t thickness) {
    rect2_t px = __squaref_to_px(self, square);
    canvas_draw_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px), color, thickness);
}

void canvas_draw_boundsf(canvas_t *self, bounds2f_t *bounds, color_t color, dim_t thickness) {
    rect2_t px = __boundsf_to_px(self, bounds);
    canvas_draw_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px), color, thickness);
}

void canvas_draw_round_rect_shapef(canvas_t *self, round_rect2f_t *rrect, color_t color, dim_t thickness) {
    rect2_t px = __rectf_to_px(self, &rrect->rect);
    canvas_draw_round_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px),
        canvas_rf_to_px(self, rrect->r), color, thickness);
}

void canvas_draw_circle_shapef(canvas_t *self, circle2f_t *circle, color_t color, dim_t thickness) {
    canvas_draw_circlef(self, circle->center.x, circle->center.y, circle->radius, color, thickness);
}

void canvas_draw_triangle_shapef(canvas_t *self, triangle2f_t *triangle, color_t color, dim_t thickness) {
    canvas_draw_trianglef(self, triangle->p0.x, triangle->p0.y, triangle->p1.x, triangle->p1.y,
        triangle->p2.x, triangle->p2.y, color, thickness);
}

void canvas_draw_polygon_shapef(canvas_t *self, polygon2f_t *polygon, color_t color, dim_t thickness) {
    // vector2_t and pt2f_t are both a pair of floats, x then y
    canvas_draw_polygonf(self, (pt2f_t *)polygon->pts, (dim_t)polygon->pt_count, color, thickness);
}

void canvas_fill_rect_shapef(canvas_t *self, rect2f_t *rect, color_t color) {
    rect2_t px = __rectf_to_px(self, rect);
    canvas_fill_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px), color);
}

void canvas_fill_square_shapef(canvas_t *self, square2f_t *square, color_t color) {
    rect2_t px = __squaref_to_px(self, square);
    canvas_fill_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px), color);
}

void canvas_fill_boundsf(canvas_t *self, bounds2f_t *bounds, color_t color) {
    rect2_t px = __boundsf_to_px(self, bounds);
    canvas_fill_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px), color);
}

void canvas_fill_round_rect_shapef(canvas_t *self, round_rect2f_t *rrect, color_t color) {
    rect2_t px = __rectf_to_px(self, &rrect->rect);
    canvas_fill_round_rect(self, px.tl.x, px.tl.y, rect2_width(&px), rect2_height(&px),
        canvas_rf_to_px(self, rrect->r), color);
}

void canvas_fill_circle_shapef(canvas_t *self, circle2f_t *circle, color_t color) {
    canvas_fill_circlef(self, circle->center.x, circle->center.y, circle->radius, color);
}

void canvas_draw_ellipse_shapef(canvas_t *self, ellipse2f_t *ellipse, color_t color, dim_t thickness) {
    canvas_draw_ellipsef(self, ellipse->center.x, ellipse->center.y, ellipse->radius.x, ellipse->radius.y, color, thickness);
}

void canvas_fill_ellipse_shapef(canvas_t *self, ellipse2f_t *ellipse, color_t color) {
    canvas_fill_ellipsef(self, ellipse->center.x, ellipse->center.y, ellipse->radius.x, ellipse->radius.y, color);
}

void canvas_fill_triangle_shapef(canvas_t *self, triangle2f_t *triangle, color_t color) {
    canvas_fill_trianglef(self, triangle->p0.x, triangle->p0.y, triangle->p1.x, triangle->p1.y,
        triangle->p2.x, triangle->p2.y, color);
}

void canvas_fill_polygon_shapef(canvas_t *self, polygon2f_t *polygon, color_t color) {
    canvas_fill_polygonf(self, (pt2f_t *)polygon->pts, (dim_t)polygon->pt_count, color);
}

// shape points at the float struct for `type`: rect2f_t for SHAPE_RECT, and so on.
void canvas_draw_shapef(canvas_t *self, shape_type_t type, void *shape, color_t color, dim_t thickness) {
    if (shape == NULL) return;

    switch (type) {
        case SHAPE_LINE:       canvas_draw_line_shapef(self, (line2f_t *)shape, color, thickness); break;
        case SHAPE_SQUARE:     canvas_draw_square_shapef(self, (square2f_t *)shape, color, thickness); break;
        case SHAPE_RECT:       canvas_draw_rect_shapef(self, (rect2f_t *)shape, color, thickness); break;
        case SHAPE_ROUND_RECT: canvas_draw_round_rect_shapef(self, (round_rect2f_t *)shape, color, thickness); break;
        case SHAPE_CIRCLE:     canvas_draw_circle_shapef(self, (circle2f_t *)shape, color, thickness); break;
        case SHAPE_ELLIPSE:    canvas_draw_ellipse_shapef(self, (ellipse2f_t *)shape, color, thickness); break;
        case SHAPE_TRIANGLE:   canvas_draw_triangle_shapef(self, (triangle2f_t *)shape, color, thickness); break;
        case SHAPE_POLYGON:    canvas_draw_polygon_shapef(self, (polygon2f_t *)shape, color, thickness); break;
        case SHAPE_BOUNDS:     canvas_draw_boundsf(self, (bounds2f_t *)shape, color, thickness); break;
        default: break;
    }
}

// a line has no inside, so SHAPE_LINE is ignored here
void canvas_fill_shapef(canvas_t *self, shape_type_t type, void *shape, color_t color) {
    if (shape == NULL) return;

    switch (type) {
        case SHAPE_SQUARE:     canvas_fill_square_shapef(self, (square2f_t *)shape, color); break;
        case SHAPE_RECT:       canvas_fill_rect_shapef(self, (rect2f_t *)shape, color); break;
        case SHAPE_ROUND_RECT: canvas_fill_round_rect_shapef(self, (round_rect2f_t *)shape, color); break;
        case SHAPE_CIRCLE:     canvas_fill_circle_shapef(self, (circle2f_t *)shape, color); break;
        case SHAPE_ELLIPSE:    canvas_fill_ellipse_shapef(self, (ellipse2f_t *)shape, color); break;
        case SHAPE_TRIANGLE:   canvas_fill_triangle_shapef(self, (triangle2f_t *)shape, color); break;
        case SHAPE_POLYGON:    canvas_fill_polygon_shapef(self, (polygon2f_t *)shape, color); break;
        case SHAPE_BOUNDS:     canvas_fill_boundsf(self, (bounds2f_t *)shape, color); break;
        default: break;
    }
}

#endif
