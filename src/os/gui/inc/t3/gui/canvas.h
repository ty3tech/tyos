#pragma once


#include "t3/core.h"
#include "t3/text.h"
#include "t3/math2d.h"
#include "t3/gui/color.h"
#include "t3/gui/drawing.h"
#include "t3/gui/fonts.h"


#if OS_CAPS(GUI_CANVAS)

#define CANVAS_DEFAULT_FONT &ascii_font

typedef struct __icanvas icanvas_t;

typedef struct __icanvas {
    drawing_surface_t *surface;
    void (*draw_circle)(icanvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color, dim_t thickness);
    void (*draw_hline)(icanvas_t *self, pt1_t x, pt1_t y, dim_t w, color_t color, dim_t thickness);
    void (*draw_triangle)(icanvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color, dim_t thickness);
    impl_t impl;
} icanvas_t;

typedef struct {
    drawing_surface_t *surface;
    text_wrap_t wrap_text;
    font_t *default_font;
    color_t clear_color;
    len_t draw_count;
    nullable_rect2_t scissor;
    impl_t impl;
} canvas_t;

typedef struct {
    color_t *bg_color;
    bounds2_t *bounds;
    text_wrap_t wrap;
    font_t *font;
    uint8_t font_size;
    size2_t *out_size;
    text_encoding_t encoding;
} canvas_text_params_t;


code_t canvas_init(canvas_t *self, drawing_surface_t *surface, font_t *default_font);
void canvas_set_surface(canvas_t *self, drawing_surface_t *surface);

void canvas_draw_px(canvas_t *self, pt1_t x, pt1_t y, color_t color);
void canvas_clear(canvas_t *self);
void canvas_fill(canvas_t *self, color_t color);
void canvas_set_scissor(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h);
void canvas_set_scissor_rect(canvas_t *self, rect2_t *rect);
void canvas_clear_scissor(canvas_t *self);

// primitive shapes
void canvas_draw_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color, dim_t thickness);
void canvas_draw_hline(canvas_t *self, pt1_t x, pt1_t y, dim_t w, color_t color, dim_t thickness);
void canvas_draw_line(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, color_t color, dim_t thickness);
void canvas_draw_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color, dim_t thickness);
void canvas_draw_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color, dim_t thickness);
void canvas_draw_rect_corners(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, rect2_corners_t r, color_t color, dim_t thickness);
void canvas_draw_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color, dim_t thickness);
void canvas_draw_vline(canvas_t *self, pt1_t x, pt1_t y, dim_t h, color_t color, dim_t thickness);
void canvas_draw_polygon(canvas_t *self, pt2_t *points, dim_t point_count, color_t color, dim_t thickness);
void canvas_draw_polyline(canvas_t *self, pt2_t *points, dim_t point_count, color_t color, dim_t thickness);
void canvas_draw_arc(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, float start_angle, float end_angle, color_t color, dim_t thickness);
void canvas_draw_curve(canvas_t *self, pt2_t begin, pt2_t ctrl0, pt2_t ctrl1, pt2_t end, color_t color, dim_t thickness);

void canvas_fill_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
void canvas_fill_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color);
void canvas_fill_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color);
void canvas_fill_rect_corners(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, rect2_corners_t r, color_t color);
void canvas_fill_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color);
void canvas_fill_arc(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, float start_angle, float end_angle, color_t color);
void canvas_fill_polygon(canvas_t *self, pt2_t *points, dim_t point_count, color_t color);

// struct shapes
void canvas_draw_border(canvas_t *self, bounds2_t *bounds, spacing_t *border, border_placement_t placement, line_style_t style, color_t color);
void canvas_draw_bounds(canvas_t *self, bounds2_t *bounds, color_t color, dim_t thickness);
void canvas_draw_circle_shape(canvas_t *self, circle2_t *circle, color_t color, dim_t thickness);
void canvas_draw_line_shape(canvas_t *self, line2_t *line, color_t color, dim_t thickness);
void canvas_draw_rect_shape(canvas_t *self, rect2_t *rect, color_t color, dim_t thickness);
void canvas_draw_round_rect_shape(canvas_t *self, round_rect2_t *rect, color_t color, dim_t thickness);
void canvas_draw_shape(canvas_t *self, shape_type_t type, void *shape, color_t color, dim_t thickness);
void canvas_draw_square_shape(canvas_t *self, square2_t *square, color_t color, dim_t thickness);
void canvas_draw_triangle_shape(canvas_t *self, triangle2_t *triangle, color_t color, dim_t thickness);

void canvas_fill_bounds(canvas_t *self, bounds2_t *bounds, color_t color);
void canvas_fill_circle_shape(canvas_t *self, circle2_t *circle, color_t color);
void canvas_fill_rect_shape(canvas_t *self, rect2_t *rect, color_t color);
void canvas_fill_square_shape(canvas_t *self, square2_t *square, color_t color);
void canvas_fill_round_rect_shape(canvas_t *self, round_rect2_t *rect, color_t color);
void canvas_fill_triangle_shape(canvas_t *self, triangle2_t *triangle, color_t color);
void canvas_fill_shape(canvas_t *self, shape_type_t type, void *shape, color_t color);
void canvas_fill_arc(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, float start_angle, float end_angle, color_t color);
void canvas_fill_polygon(canvas_t *self, pt2_t *points, dim_t point_count, color_t color);


#if OS_CAPS(GUI_FONTS)
// Text
font_t *canvas_get_default_font(canvas_t *self);
void canvas_set_default_font(canvas_t *self, font_t *font);
void canvas_set_text_wrap(canvas_t *self, text_wrap_t wrap);
void canvas_draw_char(canvas_t *self, pt1_t x, pt1_t y, char c, color_t color, color_t *bg_color,  
    font_t *font, font_size_t font_size);
void canvas_draw_text(canvas_t *self, pt1_t x, pt1_t y, const char *text, color_t color, 
    color_t *bg_color, font_t *font, font_size_t font_size, size2_t *out_size);
void canvas_draw_text_bounds(canvas_t *self, bounds2_t *bounds, const char *text, text_wrap_t wrap, 
    color_t color, color_t *bg_color, font_t *font, font_size_t font_size, dim_t line_spacing);
void canvas_draw_char16(canvas_t *self, pt1_t x, pt1_t y, char16_t c, color_t color, color_t *bg_color,  
    font_t *font, font_size_t font_size);
void canvas_draw_text16(canvas_t *self, pt1_t x, pt1_t y, const char16_t *text, color_t color, 
    color_t *bg_color, font_t *font, font_size_t font_size, size2_t *out_size);
void canvas_draw_text_bounds16(canvas_t *self, bounds2_t *bounds, const char16_t *text, text_wrap_t wrap, 
    color_t color, color_t *bg_color, font_t *font, font_size_t font_size, dim_t line_spacing);

#endif

#endif