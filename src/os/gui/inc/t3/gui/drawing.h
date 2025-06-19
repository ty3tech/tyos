#pragma once

#include "t3/core.h"
#include "t3/math2d.h"
#include "t3/gui/color.h"


#if OS_CAPS(GUI_DRAWING)


struct __drawing_surface;


typedef enum {
    TEXT_WRAP_NONE,
    TEXT_WRAP_CHAR,
    TEXT_WRAP_WORD
} text_wrap_t;

typedef enum {
    TEXT_ALIGN_LEFT,
    TEXT_ALIGN_CENTER,
    TEXT_ALIGN_RIGHT,
    TEXT_ALIGN_JUSTIFY,
} text_align_t;

typedef enum {
    BORDER_PLACEMENT_INNER,
    BORDER_PLACEMENT_OUTER,
    BORDER_PLACEMENT_CENTER,
} border_placement_t;

typedef enum {
    LINE_STYLE_NONE,
    LINE_STYLE_SOLID,
    LINE_STYLE_DASHED,
    LINE_STYLE_DOTTED,
    LINE_STYLE_DASH_DOT,
} line_style_t;

typedef struct {
    color_t color;
    udim_t thickness;
    line_style_t style;
} gui_line_t;

typedef code_t (*surface_draw_px_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color);
typedef code_t (*surface_draw_px_alpha_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color, uint8_t alpha);
typedef code_t (*surface_fill_rect_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);


typedef struct __drawing_surface {
    rect2_t rect;
    color_mode_t color_mode;
    alpha_compositing_t alpha_compositing_op;
    surface_draw_px_t draw_px;
    surface_draw_px_alpha_t draw_px_alpha;
    surface_fill_rect_t fill_rect;
    text_wrap_t wrap_text;
    impl_t impl;
} drawing_surface_t;


void drawing_surface_init(drawing_surface_t *self, rect2_t rect, 
    color_mode_t color_mode, alpha_compositing_t alpha_compositing_op,
    code_t (*draw_px)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color),
    code_t (*draw_px_alpha)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color, uint8_t alpha),
    code_t (*fill_rect)(drawing_surface_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color));
void drawing_surface_set_wrap(drawing_surface_t *self, text_wrap_t wrap_text);

#endif