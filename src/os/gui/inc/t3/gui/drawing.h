#pragma once

#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/math2d.h"
#include "t3/shapes.h"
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

typedef enum {
    DRAWING_SURFACE_TYPE_NONE = 0,
    DRAWING_SURFACE_TYPE_DISPLAY,
    DRAWING_SURFACE_TYPE_FRAMEBUF,
    DRAWING_SURFACE_TYPE_CUSTOM,
} drawing_surface_type_t;

typedef enum {
    DRAWING_SURFACE_ROTATION_0 = 0,
    DRAWING_SURFACE_ROTATION_90 = 90,
    DRAWING_SURFACE_ROTATION_180 = 180,
    DRAWING_SURFACE_ROTATION_270 = 270,
} drawing_surface_rotation_t;

typedef code_t (*surface_draw_px_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color);
typedef code_t (*surface_draw_px_alpha_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color, uint8_t alpha);
typedef code_t (*surface_fill_rect_t)(struct __drawing_surface *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
typedef code_t (*surface_draw_t)(struct __drawing_surface *self, rect2_t *area, byte_t *px_map);


typedef struct __drawing_surface {
    drawing_surface_type_t surface_type;
    // the surface as it is drawn to now: the coordinate space of every draw call. it is
    // kept up to date by drawing_surface_rotate, so at 90 or 270 its width and height
    // are those of native_rect swapped. read it directly; don't rotate it again.
    rect2_t rect;
    // the surface at rotation 0, as given to drawing_surface_init. only code that deals
    // with the physical layout (a display driver, say) should need it.
    rect2_t native_rect;
    color_mode_t color_mode;
    // set with drawing_surface_rotate, which also updates rect
    drawing_surface_rotation_t rotation;
    alpha_compositing_t alpha_compositing_op;
    surface_draw_px_t draw_px;
    surface_draw_px_alpha_t draw_px_alpha;
    surface_fill_rect_t fill_rect;
    surface_draw_t draw;
#if OS_CAPS(CORE_EVENTS)
    event_t on_draw_completed;
    event_t on_rotation_changed;
#else
    void (*on_draw_completed)(struct __drawing_surface *self);
#endif
    text_wrap_t wrap_text;
    impl_t impl;
} drawing_surface_t;

typedef struct {
    color_mode_t color_mode;
    drawing_surface_rotation_t rotation;
    alpha_compositing_t alpha_compositing_op;
    surface_draw_px_t draw_px;
    surface_draw_px_alpha_t draw_px_alpha;
    surface_fill_rect_t fill_rect;
    surface_draw_t draw;
#if OS_CAPS(CORE_EVENTS)
    event_t on_draw_completed;
#else
    void (*on_draw_completed)(struct __drawing_surface *self);
#endif
    text_wrap_t wrap_text;
    impl_t impl;
} drawing_surface_config_t;
#if OS_CAPS(CORE_EVENTS)
#define DRAWING_SURFACE_CONFIG_EVENTS_DEFAULTS  \
    .on_draw_completed = {0}
#else
#define DRAWING_SURFACE_CONFIG_EVENTS_DEFAULTS \
    .on_draw_completed = NULL
#endif
#define DRAWING_SURFACE_CONFIG_DEFAULTS \
    .color_mode = COLOR_MODE_DEFAULT, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .alpha_compositing_op = ALPHA_COMPOSITING_NONE, \
    .draw_px = NULL, \
    .draw_px_alpha = NULL, \
    .fill_rect = NULL, \
    .draw = NULL, \
    DRAWING_SURFACE_CONFIG_EVENTS_DEFAULTS, \
    .wrap_text = TEXT_WRAP_NONE, \
    .impl = NULL
#define DRAWING_SURFACE_CONFIG(...) CONFIG(drawing_surface_config_t, DRAWING_SURFACE_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))

code_t drawing_surface_init(drawing_surface_t *self, drawing_surface_type_t surface_type, rect2_t *rect, drawing_surface_config_t *config);
// void drawing_surface_init(drawing_surface_t *self, rect2_t rect,
//     color_mode_t color_mode, alpha_compositing_t alpha_compositing_op,
//     code_t (*draw_px)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color),
//     code_t (*draw_px_alpha)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color, uint8_t alpha),
//     code_t (*fill_rect)(drawing_surface_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color),
//     code_t (*draw)(drawing_surface_t *self, rect2_t *area, byte_t *px_map));
void drawing_surface_set_wrap(drawing_surface_t *self, text_wrap_t wrap_text);
// can be called by an external component to signal that asynchronous drawing is complete
code_t drawing_surface_async_draw_completed(drawing_surface_t *self);
// in these three, rotate=true gives the surface as it is drawn to now (the same as
// reading self->rect), and rotate=false gives it at rotation 0 (native_rect).
size2_t drawing_surface_get_dimensions(drawing_surface_t *self, bool rotate);
rect2_t drawing_surface_get_rect(drawing_surface_t *self, bool rotate);
bounds2_t drawing_surface_get_bounds(drawing_surface_t *self, anchor_t anchor, bool rotate);
// sets the rotation, measured from the native orientation (not added to the current one),
// and updates self->rect to match. calling it twice with the same value changes nothing.
code_t drawing_surface_rotate(drawing_surface_t *self, drawing_surface_rotation_t rotation);

#endif