// https://github.com/bablokb/pico-st7735/tree/main

#include "t3/gui/canvas.h"


#include <stdint.h>
#include <stdlib.h>
#include "t3/gui/canvas.h"
#include "t3/gui/fonts.h"



#if OS_CAPS_AND(GUI_CANVAS, CORE_MATH2DF)


#define _swap(a, b) { int16_t _t = a; a = b; b = _t; }


// CANVAS
code_t canvas_init(canvas_t *self, drawing_surface_t *surface, font_t *default_font) {
    validatec(self != NULL && surface != NULL, CODE_NULL_REF);
    
    self->wrap_text = TEXT_WRAP_NONE;
    self->clear_color = COLOR_BLACK;
    self->scissor.has_value = false;
    self->draw_count = 0;
    self->default_font = default_font;
#if OS_CAPS(CORE_MATH2DF)
    self->fmode = CANVASF_MODE_REL;
#endif

    canvas_set_surface(self, surface);
    return CODE_SUCCESS;
}

void canvas_set_surface(canvas_t *self, drawing_surface_t *surface) {
    self->surface = surface;
    self->surface->wrap_text = self->wrap_text;
}

void canvas_clear(canvas_t *self) {
    if (self->surface == NULL) return;

    canvas_fill(self, self->clear_color);
}

void canvas_set_scissor(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h) {
    self->scissor.rect.tl = (pt2_t){x, y};
    self->scissor.rect.br = (pt2_t){x + w, y + h};
    self->scissor.has_value = true;
}

void canvas_set_scissor_rect(canvas_t *self, rect2_t *rect) {
    self->scissor.rect = *rect;
    self->scissor.has_value = true;
}

void canvas_set_scissor_bounds(canvas_t *self, bounds2_t *bounds) {
    // TODO: take bounds->anchor into account?
    self->scissor.rect.tl = bounds->pos;
    self->scissor.rect.br = (pt2_t){bounds->pos.x + bounds->size.width, bounds->pos.y + bounds->size.height};
    self->scissor.has_value = true;
}

void canvas_clear_scissor(canvas_t *self) {
    self->scissor = (nullable_rect2_t){0};
}

static void __canvas_draw_px(canvas_t *self, pt1_t x, pt1_t y, color_t color) {
    rect2_t *bounds = self->scissor.has_value ? &self->scissor.rect : &self->surface->rect;
    if (!rect2_contains_pt(bounds, (pt2_t){x, y})) {
        return; // CODE_OUT_OF_BOUNDS;
    }

    self->surface->draw_px(self->surface, x, y, color);
    self->draw_count++;
}


void canvas_draw_px(canvas_t *self, pt1_t x, pt1_t y, color_t color) {
    if (self->surface != NULL) {
        __canvas_draw_px(self, x, y, color);
    }
}

void canvas_draw_hline(canvas_t *self, pt1_t x, pt1_t y, dim_t w, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    canvas_fill_rect(self, x, y, w, thickness, color);
}


void canvas_draw_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    canvas_draw_line(self, x0, y0, x1, y1, color, thickness);
    canvas_draw_line(self, x1, y1, x2, y2, color, thickness);
    canvas_draw_line(self, x2, y2, x0, y0, color, thickness);
}

void canvas_draw_vline(canvas_t *self, pt1_t x, pt1_t y, dim_t h, color_t color, dim_t thickness){
    if (self->surface == NULL) return;
    else if (thickness == 0) return;
    
    canvas_fill_rect(self, x, y, thickness, h, color);
}

void canvas_draw_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    pt1_t f, ddF_x, ddF_y, x, y;
    f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    canvas_draw_px(self, x0  , y0 + r, color);
    canvas_draw_px(self, x0  , y0 - r, color);
    canvas_draw_px(self, x0+r, y0    , color);
    canvas_draw_px(self, x0-r, y0    , color);
    while (x < y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;
        canvas_draw_px(self, x0 + x, y0 + y, color);
        canvas_draw_px(self, x0 - x, y0 + y, color);
        canvas_draw_px(self, x0 + x, y0 - y, color);
        canvas_draw_px(self, x0 - x, y0 - y, color);
        canvas_draw_px(self, x0 + y, y0 + x, color);
        canvas_draw_px(self, x0 - y, y0 + x, color);
        canvas_draw_px(self, x0 + y, y0 - x, color);
        canvas_draw_px(self, x0 - y, y0 - x, color);
    }
}

// the canvas_*f floating-point variants are in canvasf.c

void canvas_draw_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    canvas_draw_hline(self, x, y, w, color, thickness);
    canvas_draw_hline(self, x, y + h - 1, w, color, thickness);
    canvas_draw_vline(self, x, y, h, color, thickness);
    canvas_draw_vline(self, x + w - 1, y, h, color, thickness);
}

void canvas_draw_line(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    int16_t steep, dx, dy, err, ystep;
    steep = abs(y1 - y0) > abs(x1 - x0);
    if (steep) {
        _swap(x0,y0);
        _swap(x1,y1);
    }
    if (x0 > x1) {
        _swap(x0,x1);
        _swap(y0,y1);
    }
    dx = x1 - x0;
    dy = abs(y1-y0);

    err = dx / 2;
    if (y0 < y1) {
        ystep = 1;
    } else {
        ystep = -1;
    }

    for (; x0<=x1; x0++) {
        if (steep) {
            canvas_draw_px(self, y0, x0, color);
        } else {
            canvas_draw_px(self, x0, y0, color);
        }
        err -= dy;
        if (err < 0) {
            y0 += ystep;
            err += dx;
        }
    }
}

static void __canvas_draw_corner(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, uint8_t cornername, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    pt1_t f, ddF_x, ddF_y, x, y;
    f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    while (x<y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f     += ddF_y;
        }
        x++;
        ddF_x += 2;
        f     += ddF_x;
        if (cornername & 0x4) {
            canvas_draw_px(self, x0 + x, y0 + y, color);
            canvas_draw_px(self, x0 + y, y0 + x, color);
        }
        if (cornername & 0x2) {
            canvas_draw_px(self, x0 + x, y0 - y, color);
            canvas_draw_px(self, x0 + y, y0 - x, color);
        }
        if (cornername & 0x8) {
            canvas_draw_px(self, x0 - y, y0 + x, color);
            canvas_draw_px(self, x0 - x, y0 + y, color);
        }
        if (cornername & 0x1) {
            canvas_draw_px(self, x0 - y, y0 - x, color);
            canvas_draw_px(self, x0 - x, y0 - y, color);
        }
    }
}

void canvas_draw_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    canvas_draw_hline(self, x+r  , y    , w-2*r, color, thickness);
    canvas_draw_hline(self, x+r  , y+h-1, w-2*r, color, thickness);
    canvas_draw_vline(self, x    , y+r  , h-2*r, color, thickness);
    canvas_draw_vline(self, x+w-1, y+r  , h-2*r, color, thickness);
    __canvas_draw_corner(self, x+r    , y+r    , r, 1, color, thickness);
    __canvas_draw_corner(self, x+w-r-1, y+r    , r, 2, color, thickness);
    __canvas_draw_corner(self, x+w-r-1, y+h-r-1, r, 4, color, thickness);
    __canvas_draw_corner(self, x+r    , y+h-r-1, r, 8, color, thickness);
}

void __canvas_draw_rect_corners(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, rect2_corners_t r, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    canvas_draw_hline(self, x+r.tl  , y    , w-(r.tl+r.tr), color, thickness);
    canvas_draw_hline(self, x+r.bl  , y+h-1, w-(r.bl+r.br), color, thickness);
    
    canvas_draw_vline(self, x    , y+r.tr  , h-(r.tr+r.br), color, thickness);
    canvas_draw_vline(self, x+w-1, y+r.br  , h-(r.tr+r.br), color, thickness);

    __canvas_draw_corner(self, x+r.tl    , y+r.tl    , r.tl, 1, color, thickness);
    __canvas_draw_corner(self, x+w-r.tr-1, y+r.tr    , r.tr, 2, color, thickness);
    __canvas_draw_corner(self, x+w-r.br-1, y+h-r.br-1, r.br, 4, color, thickness);
    __canvas_draw_corner(self, x+r.bl    , y+h-r.bl-1, r.bl, 8, color, thickness);
}

void canvas_draw_polygon(canvas_t *self, pt2_t *points, dim_t point_count, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    for (dim_t i = 0; i < point_count - 1; i++) {
        canvas_draw_line(self, points[i].x, points[i].y, points[i+1].x, points[i+1].y, color, thickness);
    }
    canvas_draw_line(self, points[point_count-1].x, points[point_count-1].y, points[0].x, points[0].y, color, thickness);
}

void canvas_draw_polyline(canvas_t *self, pt2_t *points, dim_t point_count, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    for (dim_t i = 0; i < point_count - 1; i++) {
        canvas_draw_line(self, points[i].x, points[i].y, points[i+1].x, points[i+1].y, color, thickness);
    }
}

void canvas_draw_arc(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, float start_angle, float end_angle, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    int16_t x, y;
    float angle;
    for (angle = start_angle; angle <= end_angle; angle += 0.01) {
        x = x0 + r * cos(angle);
        y = y0 + r * sin(angle);
        canvas_draw_px(self, x, y, color);
    }
}

void canvas_draw_curve(canvas_t *self, pt2_t begin, pt2_t ctrl0, pt2_t ctrl1, pt2_t end, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    else if (thickness == 0) return;

    float t;
    pt2_t last = begin;
    for (t = 0.0; t <= 1.0; t += 0.01) {
        // TODO: ...verify this is correct
        pt2_t next = (pt2_t){
            .x = (1-t)*(1-t)*(1-t)*begin.x + 3*(1-t)*(1-t)*t*ctrl0.x + 3*(1-t)*t*t*ctrl1.x + t*t*t*end.x,
            .y = (1-t)*(1-t)*(1-t)*begin.y + 3*(1-t)*(1-t)*t*ctrl0.y + 3*(1-t)*t*t*ctrl1.y + t*t*t*end.y
        };
        canvas_draw_line(self, last.x, last.y, next.x, next.y, color, thickness);
        last = next;
    }
}


static void __canvas_fill_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    // TODO: account for scrolling here? if drawing off-canvas?
    if ((x >= rect2_width(&self->surface->rect)) || (y >= rect2_height(&self->surface->rect))) {
        // if rect starts off canvas, then the entire thing will be off screen
        return; // CODE_OUT_OF_BOUNDS;
    }

    // if rect is partially visible, crop it to only the visible rectangle
    if (x < 0) {
        w += x;
        x = 0;
    }
    if ((x + (w - 1)) >= rect2_width(&self->surface->rect)) {
        w = rect2_width(&self->surface->rect) - x;
    }

    if (y < 0) {
        h += y;
        y = 0;
    }
    if ((y + (h - 1)) >= rect2_height(&self->surface->rect)) {
        h = rect2_height(&self->surface->rect) - y;
    }

    // if  rect has no dimension after adjustments, then ignore it
    if (w < 1 || h < 1) {
        return; // CODE_INVALID_SIZE;
    }

    self->surface->fill_rect(self->surface, x, y, w, h, color);
    self->draw_count++;
}

void canvas_fill_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    if (self->surface == NULL) return;
    
    __canvas_fill_rect(self, x, y, w, h, color);
}

void canvas_fill(canvas_t *self, color_t color) {
    if (self->surface == NULL) return;

    canvas_fill_rect(self, 0, 0, rect2_width(&self->surface->rect), rect2_height(&self->surface->rect), color);
}

static void __canvas_fill_corner(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, uint8_t cornername, int16_t delta, color_t color) {
    if (self->surface == NULL) return;
        
    pt1_t f, ddF_x, ddF_y, x, y;
    f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    while (x<y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f     += ddF_y;
        }
        x++;
        ddF_x += 2;
        f     += ddF_x;

        if (cornername & 0x1) {
            canvas_draw_vline(self, x0+x, y0-y, 2*y+1+delta, color, 1);
            canvas_draw_vline(self, x0+y, y0-x, 2*x+1+delta, color, 1);
        }
        if (cornername & 0x2) {
            canvas_draw_vline(self, x0-x, y0-y, 2*y+1+delta, color, 1);
            canvas_draw_vline(self, x0-y, y0-x, 2*x+1+delta, color, 1);
        }
    }
}

void canvas_fill_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color) {
    if (self->surface == NULL) return;
    
    canvas_draw_vline(self, x0, y0 - r, 2 * r + 1, color, 1);
    __canvas_fill_corner(self, x0, y0, r, 3, 0, color);
}

//**** ellipses ****//
// An ellipse is drawn a row at a time. For the row dy pixels above or below the centre,
// __ellipse_extent gives how far the ellipse reaches to each side of the centre column.
// Filling draws that whole span. An outline draws the part of the span that is not
// inside a second, smaller ellipse (the radii less the thickness), so the line is
// `thickness` pixels wide, measured inwards from the given radii.

// how far an ellipse of radii rx, ry reaches sideways from its centre column on the row
// dy away from the centre. -1 when the row is above or below the ellipse.
static dim_t __ellipse_extent(dim_t rx, dim_t ry, dim_t dy) {
    if (dy < 0) dy = -dy;
    if (rx < 0 || ry < 0 || dy > ry) return -1;
    if (ry == 0) return rx;

    float t = (float)dy / (float)ry;
    return (dim_t)roundf((float)rx * sqrtf(1.0f - (t * t)));
}

void canvas_fill_ellipse(canvas_t *self, pt1_t x0, pt1_t y0, dim_t rx, dim_t ry, color_t color) {
    if (self->surface == NULL) return;
    if (rx < 0 || ry < 0) return;

    for (dim_t dy = -ry; dy <= ry; dy++) {
        dim_t x = __ellipse_extent(rx, ry, dy);
        canvas_fill_rect(self, x0 - x, y0 + dy, (2 * x) + 1, 1, color);
    }
}

void canvas_draw_ellipse(canvas_t *self, pt1_t x0, pt1_t y0, dim_t rx, dim_t ry, color_t color, dim_t thickness) {
    if (self->surface == NULL) return;
    if (thickness <= 0 || rx < 0 || ry < 0) return;

    // the hole in the middle. when the line is as thick as the ellipse there isn't one.
    dim_t irx = rx - thickness;
    dim_t iry = ry - thickness;
    if (irx < 0 || iry < 0) {
        canvas_fill_ellipse(self, x0, y0, rx, ry, color);
        return;
    }

    for (dim_t dy = -ry; dy <= ry; dy++) {
        dim_t outer = __ellipse_extent(rx, ry, dy);
        dim_t inner = __ellipse_extent(irx, iry, dy);

        // the line on this row runs from just outside the hole to the outer edge. two
        // limits on the hole keep the outline closed:
        //  - it must not reach past the outer edge of the next row out from the centre,
        //    or a flat ellipse gets a break where its edge steps sideways by more than a
        //    pixel. on the first and last row there is no next row (-1), so the whole
        //    row is drawn, which closes the top and bottom.
        //  - it leaves at least one pixel of line each side.
        dim_t next_outer = __ellipse_extent(rx, ry, (dy < 0 ? -dy : dy) + 1);
        if (inner > next_outer) inner = next_outer;
        if (inner > outer - 1) inner = outer - 1;

        if (inner < 0) {
            canvas_fill_rect(self, x0 - outer, y0 + dy, (2 * outer) + 1, 1, color);
        } else {
            dim_t w = outer - inner;
            canvas_fill_rect(self, x0 - outer, y0 + dy, w, 1, color);
            canvas_fill_rect(self, x0 + inner + 1, y0 + dy, w, 1, color);
        }
    }
}

void canvas_draw_polygon_shape(canvas_t *self, polygon2_t *polygon, color_t color, dim_t thickness) {
    canvas_draw_polygon(self, polygon->pts, (dim_t)polygon->pt_count, color, thickness);
}

void canvas_fill_polygon_shape(canvas_t *self, polygon2_t *polygon, color_t color) {
    canvas_fill_polygon(self, polygon->pts, (dim_t)polygon->pt_count, color);
}

void canvas_draw_ellipse_shape(canvas_t *self, ellipse2_t *ellipse, color_t color, dim_t thickness) {
    canvas_draw_ellipse(self, ellipse->center.x, ellipse->center.y, ellipse->radius.width, ellipse->radius.height, color, thickness);
}

void canvas_fill_ellipse_shape(canvas_t *self, ellipse2_t *ellipse, color_t color) {
    canvas_fill_ellipse(self, ellipse->center.x, ellipse->center.y, ellipse->radius.width, ellipse->radius.height, color);
}

void canvas_fill_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color) {
    if (self->surface == NULL) return;

    canvas_fill_rect(self, x+r, y, w-2*r, h, color);
    __canvas_fill_corner(self, x+w-r-1, y+r, r, 1, h-2*r-1, color);
    __canvas_fill_corner(self, x+r    , y+r, r, 2, h-2*r-1, color);
}

void __canvas_fill_rect_corners(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, rect2_corners_t r, color_t color) {
    if (self->surface == NULL) return;

    canvas_fill_rect(self, x+r.tl, y, w-(r.tl + r.tr), h, color);
    __canvas_fill_corner(self, x+w-r.tr-1, y+r.tr, r.tr, 1, h-2*r.tr-1, color);
    // __canvas_fill_corner(self, x+w-r-1, y+r, r, 1, h-2*r-1, color);
    __canvas_fill_corner(self, x+r.tl    , y+r.tl, r.tl, 2, h-2*r.tl-1, color);
    // __canvas_fill_corner(self, x+r    , y+r, r, 2, h-2*r-1, color);
}

void canvas_fill_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color) {
    if (self->surface == NULL) return;

    int16_t a, b, y, last, dx01, dy01, dx02, dy02, dx12, dy12, sa, sb;
    // Sort coordinates by Y order (y2 >= y1 >= y0)
    if (y0 > y1) {
        _swap(y0, y1); _swap(x0, x1);
    }
    if (y1 > y2) {
        _swap(y2, y1); _swap(x2, x1);
    }
    if (y0 > y1) {
        _swap(y0, y1); _swap(x0, x1);
    }
    if (y0 == y2) { 
        a = b = x0;
        if(x1 < a)      a = x1;
        else if(x1 > b) b = x1;
        if(x2 < a)      a = x2;
        else if(x2 > b) b = x2;
        canvas_draw_hline(self, a, y0, b-a+1, color, 1);
        return;
    }
        dx01 = x1 - x0;
        dy01 = y1 - y0;
        dx02 = x2 - x0;
        dy02 = y2 - y0;
        dx12 = x2 - x1;
        dy12 = y2 - y1;
        sa   = 0;
        sb   = 0;
    if (y1 == y2) last = y1;   
    else         last = y1-1; 
    for (y=y0; y<=last; y++) {
        a   = x0 + sa / dy01;
        b   = x0 + sb / dy02;
        sa += dx01;
        sb += dx02;
        if(a > b) _swap(a,b);
        canvas_draw_hline(self, a, y, b - a + 1, color, 1);
    }

    sa = dx12 * (y - y1);
    sb = dx02 * (y - y0);
    for (; y<=y2; y++) {
        a   = x1 + sa / dy12;
        b   = x0 + sb / dy02;
        sa += dx12;
        sb += dx02;
        if(a > b) _swap(a,b);
        canvas_draw_hline(self, a, y, b-a+1, color, 1);
    }
}

void canvas_fill_polygon(canvas_t *self, pt2_t *points, dim_t point_count, color_t color) {
    if (self->surface == NULL) return;
    int16_t i, j, nodes, nodeX[point_count], pixelX, pixelY, swap;

    // Loop through the rows of the image.
    for (pixelY = 0; pixelY < rect2_height(&self->surface->rect); pixelY++) {
        // Build a list of nodes.
        nodes = 0;
        j = point_count - 1;
        for (i = 0; i < point_count; i++) {
            if ((points[i].y < pixelY && points[j].y >= pixelY) || (points[j].y < pixelY && points[i].y >= pixelY)) {
                nodeX[nodes++] = (int)(points[i].x + (pixelY - points[i].y) / (float)(points[j].y - points[i].y) * (points[j].x - points[i].x));
            }
            j = i;
        }

        // Sort the nodes, via a simple “Bubble” sort.
        i = 0;
        while (i < nodes - 1) {
            if (nodeX[i] > nodeX[i + 1]) {
                swap = nodeX[i];
                nodeX[i] = nodeX[i + 1];
                nodeX[i + 1] = swap;
                if (i) i--;
            } else {
                i++;
            }
        }

        // Fill the pixels between node pairs.
        for (i = 0; i < nodes; i += 2) {
            if (nodeX[i] >= rect2_width(&self->surface->rect)) break;
            if (nodeX[i + 1] > 0) {
                if (nodeX[i] < 0) nodeX[i] = 0;
                if (nodeX[i + 1] > rect2_width(&self->surface->rect)) nodeX[i + 1] = rect2_width(&self->surface->rect);
                for (pixelX = nodeX[i]; pixelX < nodeX[i + 1]; pixelX++) {
                    canvas_draw_px(self, pixelX, pixelY, color);
                }
            }
        }
    }
}

void canvas_fill_arc(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, float start_angle, float end_angle, color_t color) {
    if (self->surface == NULL) return;

    int16_t x, y;
    float angle;
    for (angle = start_angle; angle <= end_angle; angle += 0.01) {
        x = x0 + r * cos(angle);
        y = y0 + r * sin(angle);
        canvas_draw_px(self, x, y, color);
    }
}


//======== SHAPES ========//

void canvas_draw_bounds(canvas_t *self, bounds2_t *bounds, color_t color, dim_t thickness) {
    canvas_draw_rect(self, bounds->pos.x, bounds->pos.y, bounds->size.width, bounds->size.height, color, thickness);
}

void canvas_draw_circle_shape(canvas_t *self, circle2_t *circle, color_t color, dim_t thickness) {
    canvas_draw_circle(self, circle->center.x, circle->center.y, circle->radius, color, thickness);
}

void canvas_draw_rect_shape(canvas_t *self, rect2_t *rect, color_t color, dim_t thickness) {
    canvas_draw_rect(self, rect->tl.x, rect->tl.y, rect2_width(rect), rect2_height(rect), color, thickness);
}

void canvas_draw_square_shape(canvas_t *self, square2_t *square, color_t color, dim_t thickness) {
    canvas_draw_rect(self, square->center.x - (square->size / 2), square->center.y - (square->size / 2), 
        square->size, square->size, color, thickness);
}

void canvas_draw_round_rect_shape(canvas_t *self, round_rect2_t *rrect, color_t color, dim_t thickness) {
    __canvas_draw_rect_corners(self, rrect->rect.tl.x, rrect->rect.tl.y, rect2_width(&rrect->rect), 
        rect2_height(&rrect->rect), rrect->r, color, thickness);
}

void canvas_draw_triangle_shape(canvas_t *self, triangle2_t *triangle, color_t color, dim_t thickness) {
    canvas_draw_triangle(self, triangle->p0.x, triangle->p0.y, triangle->p1.x, 
        triangle->p1.y, triangle->p2.x, triangle->p2.y, color, thickness);
}

void canvas_draw_line_shape(canvas_t *self, line2_t *line, color_t color, dim_t thickness) {
    if (line->start.x == line->end.x) {
        canvas_draw_vline(self, line->start.x, line->start.y, line->end.y - line->start.y + 1, color, thickness);
    } else if (line->start.y == line->end.y) {
        canvas_draw_hline(self, line->start.x, line->start.y, line->end.x - line->start.x + 1, color, thickness);
    } else {
        canvas_draw_line(self, line->start.x, line->start.y, line->end.x, line->end.y, color, thickness);
    }
}

void canvas_draw_border(canvas_t *self, bounds2_t *bounds, spacing_t *border, 
    border_placement_t placement, line_style_t style, color_t color) {
    // TODO: finish all placements and styles
    if (border->bottom > 0) {
        switch(placement) {
            case BORDER_PLACEMENT_CENTER:
                canvas_draw_rect(self, bounds->pos.x, bounds->pos.y + bounds->size.height - border->bottom, bounds->size.width, border->bottom, color, border->bottom);
                break;
            case BORDER_PLACEMENT_INNER:
                canvas_draw_rect(self, bounds->pos.x, bounds->pos.y + bounds->size.height - border->bottom, bounds->size.width, border->bottom, color, border->bottom);
                break;
            case BORDER_PLACEMENT_OUTER:
                canvas_draw_rect(self, bounds->pos.x, bounds->pos.y + bounds->size.height, bounds->size.width, border->bottom, color, border->bottom);
                break;
            default:
                error(CODE_UNIMPLEMENTED, "unimplemented border_placement: %u", placement);
        }
    }
    if (border->left > 0) {
        switch(placement) {
            case BORDER_PLACEMENT_CENTER:
                canvas_draw_rect(self, bounds->pos.x, bounds->pos.y, border->left, bounds->size.height, color, border->left);
                break;
            case BORDER_PLACEMENT_INNER:
            canvas_draw_rect(self, bounds->pos.x, bounds->pos.y, border->left, bounds->size.height, color, border->left);
                break;
            case BORDER_PLACEMENT_OUTER:
            canvas_draw_rect(self, bounds->pos.x - border->left, bounds->pos.y, border->left, bounds->size.height, color, border->left);
                break;
            default:
                error(CODE_UNIMPLEMENTED, "unimplemented border_placement: %u", placement);
        }
    }
    if (border->right > 0) {
        switch(placement) {
            case BORDER_PLACEMENT_CENTER:
                canvas_draw_rect(self, bounds->pos.x + bounds->size.width - border->right, bounds->pos.y, border->right, bounds->size.height, color, border->right);
                break;
            case BORDER_PLACEMENT_INNER:
                canvas_draw_rect(self, bounds->pos.x + bounds->size.width - border->right, bounds->pos.y, border->right, bounds->size.height, color, border->right);
                break;
            case BORDER_PLACEMENT_OUTER:
                canvas_draw_rect(self, bounds->pos.x + bounds->size.width, bounds->pos.y, border->right, bounds->size.height, color, border->right);
                break;
            default:
                error(CODE_UNIMPLEMENTED, "unimplemented border_placement: %u", placement);
        }
    }
    if (border->top > 0) {
        switch(placement) {
            case BORDER_PLACEMENT_CENTER:
                canvas_draw_rect(self, bounds->pos.x, bounds->pos.y, bounds->size.width, border->top, color, border->top);
                break;
            case BORDER_PLACEMENT_INNER:
                canvas_draw_rect(self, bounds->pos.x, bounds->pos.y, bounds->size.width, border->top, color, border->top);
                break;
            case BORDER_PLACEMENT_OUTER:
                canvas_draw_rect(self, bounds->pos.x, bounds->pos.y - border->top, bounds->size.width, border->top, color, border->top);
                break;
            default:
                error(CODE_UNIMPLEMENTED, "unimplemented border_placement: %u", placement);
        }
    }
}

void canvas_draw_shape(canvas_t *self, shape_type_t type, void *shape, color_t color, dim_t thickness) {
    switch (type) {
        case SHAPE_RECT:
            canvas_draw_rect_shape(self, (rect2_t *)shape, color, thickness);
            break;
        case SHAPE_BOUNDS:
            canvas_draw_bounds(self, (bounds2_t *)shape, color, thickness);
            break;
        case SHAPE_SQUARE:
            canvas_draw_square_shape(self, (square2_t *)shape, color, thickness);
            break;
        case SHAPE_ROUND_RECT:
            canvas_draw_round_rect_shape(self, (round_rect2_t *)shape, color, thickness);
            break;
        case SHAPE_CIRCLE:
            canvas_draw_circle_shape(self, (circle2_t *)shape, color, thickness);
            break;
        case SHAPE_ELLIPSE:
            canvas_draw_ellipse_shape(self, (ellipse2_t *)shape, color, thickness);
            break;
        case SHAPE_TRIANGLE:
            canvas_draw_triangle_shape(self, (triangle2_t *)shape, color, thickness);
            break;
        case SHAPE_LINE:
            canvas_draw_line_shape(self, (line2_t *)shape, color, thickness);
            break;
        case SHAPE_POLYGON:
            canvas_draw_polygon_shape(self, (polygon2_t *)shape, color, thickness);
            break;
        default:
            break;
    }
}



void canvas_fill_round_rect_shape(canvas_t *self, round_rect2_t *rrect, color_t color) {
    __canvas_fill_rect_corners(self, rrect->rect.tl.x, rrect->rect.tl.y, rect2_width(&rrect->rect), 
        rect2_height(&rrect->rect), rrect->r, color);
}

void canvas_fill_triangle_shape(canvas_t *self, triangle2_t *triangle, color_t color) {
    canvas_fill_triangle(self, triangle->p0.x, triangle->p0.y, triangle->p1.x, 
        triangle->p1.y, triangle->p2.x, triangle->p2.y, color);
}

void canvas_fill_square_shape(canvas_t *self, square2_t *square, color_t color) {
    canvas_fill_rect(self, square->center.x - (square->size / 2), square->center.y - (square->size / 2), 
        square->size, square->size, color);
}

void canvas_fill_bounds(canvas_t *self, bounds2_t *bounds, color_t color) {
    canvas_fill_rect(self, bounds->pos.x, bounds->pos.y, bounds->size.width, bounds->size.height, color);
}

void canvas_fill_circle_shape(canvas_t *self, circle2_t *circle, color_t color) {
    canvas_fill_circle(self, circle->center.x, circle->center.y, circle->radius, color);
}

void canvas_fill_rect_shape(canvas_t *self, rect2_t *rect, color_t color) {
    canvas_fill_rect(self, rect->tl.x, rect->tl.y, rect2_width(rect), rect2_height(rect), color);
}

void canvas_fill_shape(canvas_t *self, shape_type_t type, void *shape, color_t color) {
    switch (type) {
        case SHAPE_RECT:
            canvas_fill_rect_shape(self, (rect2_t *)shape, color);
            break;
        case SHAPE_ROUND_RECT:
            canvas_fill_round_rect_shape(self, (round_rect2_t *)shape, color);
            break;
        case SHAPE_SQUARE:
            canvas_fill_square_shape(self, (square2_t *)shape, color);
            break;
        case SHAPE_BOUNDS:
            canvas_fill_bounds(self, (bounds2_t *)shape, color);
            break;
        case SHAPE_CIRCLE:
            canvas_fill_circle_shape(self, (circle2_t *)shape, color);
            break;
        case SHAPE_TRIANGLE:
            canvas_fill_triangle_shape(self, (triangle2_t *)shape, color);
            break;
        case SHAPE_ELLIPSE:
            canvas_fill_ellipse_shape(self, (ellipse2_t *)shape, color);
            break;
        case SHAPE_POLYGON:
            canvas_fill_polygon_shape(self, (polygon2_t *)shape, color);
            break;
        default:
            break;
    }
}


#if OS_CAPS(GUI_FONTS)

//======== TEXT ========//
font_t *canvas_get_default_font(canvas_t *self) {
    if (self->default_font != NULL) {
        return self->default_font;
    } else {
        return font_get_default();
    }
}

void canvas_set_default_font(canvas_t *self, font_t *font) {
    self->default_font = font;
}

void canvas_set_text_wrap(canvas_t *self, text_wrap_t wrap){
    assert(self->surface != NULL);
    self->wrap_text = wrap;
    self->surface->wrap_text = wrap;
}

void canvas_draw_char(canvas_t *self, pt1_t x, pt1_t y, char c, color_t color, color_t *bg_color,  
    font_t *font, font_size_t font_size) {
    assert(self->surface != NULL);

    if (font == NULL) {
        font = self->default_font;
        if (font == NULL) {
            font = font_get_default();
            if (font == NULL) {
                error(CODE_NULL_REF, "canvas_draw_text: unable to determine a font to use");
                return;
            }
        }
    }

    if (font->draw_char == NULL) {
        error(CODE_UNIMPLEMENTED, "canvas_draw_char: font does not support draw_char");
        return;
    }
    
    font->draw_char(font, self->surface, x, y, c, color, bg_color, font_size);
}

void canvas_draw_char16(canvas_t *self, pt1_t x, pt1_t y, char16_t c, color_t color, color_t *bg_color,  
    font_t *font, font_size_t font_size) {
    if (self == NULL || self->surface == NULL) {
        error(CODE_NULL_REF, "canvas_draw_char16: canvas or surface is NULL");
        return;
    }

    if (font == NULL) {
        font = self->default_font;
        if (font == NULL) {
            font = font_get_default();
            if (font == NULL) {
                error(CODE_NULL_REF, "canvas_draw_text: unable to determine a font to use");
                return;
            }
        }
    }

    if (font->draw_char16 == NULL) {
        error(CODE_UNIMPLEMENTED, "canvas_draw_char16: font does not support draw_char16");
        return;
    }

    font->draw_char16(font, self->surface, x, y, c, color, bg_color, font_size);
}

void canvas_draw_text(canvas_t *self, pt1_t x, pt1_t y, const char *text, color_t color, 
    color_t *bg_color, font_t *font, font_size_t font_size, size2_t *out_size) {
    assert(self->surface != NULL);

    if (font == NULL) {
        font = self->default_font;
        if (font == NULL) {
            font = font_get_default();
            if (font == NULL) {
                error(CODE_NULL_REF, "canvas_draw_text: unable to determine a font to use");
                return;
            }
        }
    }

    if (font->font_family != NULL && font->font_family->fixed_size) {
        font_size_t fixed_size = font_get_fixed_size(font);
        if (fixed_size != font_size) {
            // TODO: should we look for the size here? or should the fixed size win and we change font_size to match?
            // currently this lookup happens inside the mcu_font draw_text function, but should
            // be moved here to be more universal
        }
    }
    
    if (font->draw_text == NULL) {
        error(CODE_UNIMPLEMENTED, "canvas_draw_char16: font does not support draw_text");
        return;
    }
    
    font->draw_text(font, self->surface, x, y, text, color, bg_color, font_size, out_size);
}

void canvas_draw_text16(canvas_t *self, pt1_t x, pt1_t y, const char16_t *text, color_t color, 
    color_t *bg_color, font_t *font, font_size_t font_size, size2_t *out_size) {
    assert(self->surface != NULL);

    if (font == NULL) {
        font = self->default_font;
        if (font == NULL) {
            font = font_get_default();
            if (font == NULL) {
                error(CODE_NULL_REF, "canvas_draw_text: unable to determine a font to use");
                return;
            }
        }
    }

    if (font->font_family != NULL && font->font_family->fixed_size) {
        font_size_t fixed_size = font_get_fixed_size(font);
        if (fixed_size != font_size) {
            // TODO: should we look for the size here? or should the fixed size win and we change font_size to match?
            // currently this lookup happens inside the mcu_font draw_text function, but should
            // be moved here to be more universal
        }
    }

    if (font->draw_text16 == NULL) {
        error(CODE_UNIMPLEMENTED, "canvas_draw_char16: font does not support draw_text16");
        return;
    }
    
    font->draw_text16(font, self->surface, x, y, text, color, bg_color, font_size, out_size);
}

// TODO: line spacing
void canvas_draw_text_bounds(canvas_t *self, bounds2_t *bounds, const char *text, text_wrap_t wrap, 
    color_t color, color_t *bg_color, font_t *font, font_size_t font_size, dim_t line_spacing) {
    assert(self->surface != NULL);

    if (bounds == NULL) {
        bounds2_t tmp = rect2_to_bounds2(&self->surface->rect, ANCHOR_TOP_LEFT);
        bounds = &tmp;
        // error(CODE_NULL_REF, "canvas_draw_text_bounds: bounds cannot be NULL");
        // return;
    }
    if (bounds->size.width <= 0 || bounds->size.height <= 0) {
        error(CODE_INVALID_ARGS, "canvas_draw_text_bounds: bounds size must be greater than zero");
        return;
    }

    if (font == NULL) {
        font = self->default_font;
        if (font == NULL) {
            font = font_get_default();
            if (font == NULL) {
                error(CODE_NULL_REF, "canvas_draw_text: unable to determine a font to use");
                return;
            }
        }
    }

    if (font->font_family != NULL && font->font_family->fixed_size) {
        font_size_t fixed_size = font_get_fixed_size(font);
        if (fixed_size != font_size) {
            // TODO: should we look for the size here? or should the fixed size win and we change font_size to match?
            // currently this lookup happens inside the mcu_font draw_text function, but should
            // be moved here to be more universal
        }
    }

    if (font->draw_text_bounds == NULL) {
        error(CODE_UNIMPLEMENTED, "canvas_draw_text_bounds: font does not support draw_text_bounds");
        return;
    }
    
    font->draw_text_bounds(font, self->surface, bounds, text, wrap, color, bg_color, font_size, line_spacing);
}

void canvas_draw_text_bounds16(canvas_t *self, bounds2_t *bounds, const char16_t *text, text_wrap_t wrap, 
    color_t color, color_t *bg_color, font_t *font, font_size_t font_size, dim_t line_spacing) {
    assert(self->surface != NULL);

    if (bounds == NULL) {
        error(CODE_NULL_REF, "canvas_draw_text_bounds: bounds cannot be NULL");
        return;
    }
    if (bounds->size.width <= 0 || bounds->size.height <= 0) {
        error(CODE_INVALID_ARGS, "canvas_draw_text_bounds: bounds size must be greater than zero");
        return;
    }

    if (font == NULL) {
        font = self->default_font;
        if (font == NULL) {
            font = font_get_default();
            if (font == NULL) {
                error(CODE_NULL_REF, "canvas_draw_text: unable to determine a font to use");
                return;
            }
        }
    }

    if (font->font_family != NULL && font->font_family->fixed_size) {
        font_size_t fixed_size = font_get_fixed_size(font);
        if (fixed_size != font_size) {
            // TODO: should we look for the size here? or should the fixed size win and we change font_size to match?
            // currently this lookup happens inside the mcu_font draw_text function, but should
            // be moved here to be more universal
        }
    }

    if (font->draw_text_bounds16 == NULL) {
        error(CODE_UNIMPLEMENTED, "canvas_draw_text_bounds: font does not support draw_text_bounds16");
        return;
    }
    
    font->draw_text_bounds16(font, self->surface, bounds, text, wrap, color, bg_color, font_size, line_spacing);
}



// ------ not functional yet ----------------------------------------------
// needs fat-library

#if defined TFT_ENABLE_BMP

#ifndef pixel_buffer
#define pixel_buffer  10
#endif

bool bmpDraw(int8_t x, int8_t y, int8_t *bmpname) {
    bool ec = 0, padding = 0;
    int8_t bmpdata[pixel_buffer * 3],
        planes, depth, r, g, b, col, row;
    int16 i, buffer = pixel_buffer * 3, format, bmpHeight, bmpWidth, color;
    int32 offset, compression, bmp_size, row_size, padding_factor;
    if((x >= _width) || (y >= _height))
        return false;
    if(fat16_open_file(bmpname) != 0)
        return false;
    ec |= sdcard_read_byte(address_pointer + 1, &format);
    format <<= 8;
    ec |= sdcard_read_byte(address_pointer, &format);
    if(format != 0x4D42)                           // BMP file format signature
        return false;                                // Return error
    ec |= sdcard_read_byte(address_pointer + 0x0D, &offset);
    offset <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x0C, &offset);
    offset <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x0B, &offset);
    offset <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x0A, &offset);
    ec |= sdcard_read_byte(address_pointer + 0x13, &bmpWidth);
    bmpWidth <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x12, &bmpWidth);
    ec |= sdcard_read_byte(address_pointer + 0x17, &bmpHeight);
    bmpHeight <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x16, &bmpHeight);
    ec |= sdcard_read_byte(address_pointer + 0x1A, &planes);
    ec |= sdcard_read_byte(address_pointer + 0x1C, &depth);
    ec |= sdcard_read_byte(address_pointer + 0x21, &compression);
    compression <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x20, &compression);
    compression <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x1f, &compression);
    compression <<= 8;
    ec |= sdcard_read_byte(address_pointer + 0x1e, &compression);
    if(ec != 0 || compression != 0 || depth != 24 || planes != 1)
        return false;
    bmp_size = file_size - offset;            // bmp_size: BMP image raw size
    row_size = bmp_size / bmpHeight;          // row_size: number of bytes per row
    if((x + bmpWidth  - 1) >=  _width) {      // _width is the TFT screen width
        bmpWidth = _width  - x;
        padding = 1;           //Padding = 1 ==> only upper left part will be displayed
        padding_factor = bmpWidth / pixel_buffer;
        if(bmpWidth % pixel_buffer)
        padding_factor++;
        padding_factor *= buffer;
    }
    if((y + bmpHeight - 1) >= _height) {       // _height is the TFT screen height
        offset += row_size * (bmpHeight - _height + y);  // Only upper part will be displayed
        bmpHeight = _height - y;
    }
    file_pointer     = offset;
    address_pointer += offset;
    i = buffer;
    if(_tft_type != 2){
    // Change row address order
        write_command(ST7735_MADCTL);
        if(_tft_type == 0)
        write_data(0x48);
        if(_tft_type == 1)
        write_data(0x40);
    }
    setAddrWindow(x , y, x + bmpWidth - 1, y + bmpHeight - 1);
    for(row = 0; row < bmpHeight; row++){
        for(col = 0; col < bmpWidth; col++){
        if(i >= buffer){
            i = 0;
            fat16_read_data(buffer, bmpdata);
        }
        b = bmpdata[i++];
        g = bmpdata[i++];
        r = bmpdata[i++];
        color = Color565(r, g, b);
        display_push_color(color);
        }
        if(padding == 1){
        i = buffer;
        file_pointer    += row_size - padding_factor;
        address_pointer += row_size - padding_factor;
        }
    }
    if(_tft_type != 2){
    // Return row address order as it was
        write_command(ST7735_MADCTL);
        if(_tft_type == 0)
        write_data(0xC8);
        if(_tft_type == 1)
        write_data(0xC0);
    }
    // Good BMP
    return true;
}
#endif

#endif

#endif