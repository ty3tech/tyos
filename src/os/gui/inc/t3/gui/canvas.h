#pragma once

// TODO: rename to drawing.h?

#include "t3/core.h"
#include "t3/math2d.h"
#include "t3/gui/shapes.h"
#include "t3/gui/color.h"

#define TFT_ENABLE_SHAPES
// #define TFT_ENABLE_TEXT
// #define TFT_ENABLE_TEXT

struct __drawing_surface;

typedef code_t (*surface_draw_px_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color);
typedef code_t (*surface_fill_rect_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);


typedef struct canvas {
    signed char x_pos;
    signed char y_pos;
} coordinate_system_t;

typedef struct __drawing_surface {
    rect2_t rect;
    color_mode_t color_mode;
    surface_draw_px_t draw_px;
    surface_fill_rect_t fill_rect;
    impl_t impl;
} drawing_surface_t;

typedef struct {
    drawing_surface_t *surface;
} canvas_t;


void drawing_surface_init(drawing_surface_t *self, rect2_t rect, color_mode_t color_mode,
    code_t (*draw_px)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color),
    code_t (*fill_rect)(drawing_surface_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color));


void canvas_init(canvas_t *self, drawing_surface_t *surface);
void canvas_set_surface(canvas_t *self, drawing_surface_t *surface);
void canvas_draw_px(canvas_t *self, pt1_t x, pt1_t y, color_t color);

void canvas_fill(canvas_t *self, color_t color);
void canvas_draw_vline(canvas_t *self, pt1_t x, pt1_t y, dim_t h, color_t color);
void canvas_draw_hline(canvas_t *self, pt1_t x, pt1_t y, dim_t w, color_t color);
void canvas_fill_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);


// Shapes
#if defined TFT_ENABLE_SHAPES
void canvas_draw_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color);
void canvas_fill_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color);
void canvas_draw_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
void canvas_draw_line(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, color_t color);
void canvas_draw_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color);
void canvas_fill_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color);
void canvas_draw_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color);
void canvas_fill_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color);


// void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
// void drawRectWH(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t color);
// void drawRoundRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t r, uint16_t color);
// void fillRoundRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t r, uint16_t color);
// void canvas_draw_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color);
// void drawCircleHelper(int16_t x0, int16_t y0, int16_t r, uint8_t cornername, uint16_t color);
// void fillCircleHelper(int16_t x0, int16_t y0, int16_t r, uint8_t cornername, int16_t delta, uint16_t color);
// void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
// void drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
// void fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
#endif

// Text
#if defined(TFT_ENABLE_TEXT)
void drawChar(uint8_t x, uint8_t y, uint8_t c, uint16_t color, uint16_t bg,  uint8_t size);
void setTextWrap(bool w);
void drawText(uint8_t x, uint8_t y, const char *_text, uint16_t color, uint16_t bg, uint8_t size);
#endif
