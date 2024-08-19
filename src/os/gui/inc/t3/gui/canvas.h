#pragma once


#include "t3/core.h"
#include "t3/math2d.h"
#include "t3/gui/shapes.h"
#include "t3/gui/color.h"
#include "t3/gui/drawing.h"
#include "t3/gui/fonts.h"


typedef struct {
    drawing_surface_t *surface;
    text_wrap_t wrap_text;
    font_t *font;
} canvas_t;


void canvas_init(canvas_t *self, drawing_surface_t *surface);
void canvas_set_surface(canvas_t *self, drawing_surface_t *surface);
void canvas_set_text_wrap(canvas_t *self, text_wrap_t wrap);

void canvas_draw_px(canvas_t *self, pt1_t x, pt1_t y, color_t color);
void canvas_fill(canvas_t *self, color_t color);
void canvas_draw_vline(canvas_t *self, pt1_t x, pt1_t y, dim_t h, color_t color);
void canvas_draw_hline(canvas_t *self, pt1_t x, pt1_t y, dim_t w, color_t color);
void canvas_fill_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);


// Shapes
void canvas_draw_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color);
void canvas_fill_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color);
void canvas_draw_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
void canvas_draw_line(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, color_t color);
void canvas_draw_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color);
void canvas_fill_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color);
void canvas_draw_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color);
void canvas_fill_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color);


// Text
void canvas_set_font(canvas_t *self, font_t *font);
void canvas_draw_char(canvas_t *self, pt1_t x, pt1_t y, char c, color_t color, color_t bg,  uint8_t font_size);
void canvas_draw_text(canvas_t *self, pt1_t x, pt1_t y, const char *_text, color_t color, color_t bg, uint8_t font_size);
