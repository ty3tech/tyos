#pragma once


#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/math2d.h"
#include "t3/gui/color.h"
#include "t3/gui/drawing.h"


#if OS_CAPS(GUI_FONTS)


struct __font;

typedef bool (*font_caps_t)(struct __font *font);

// extern const font_caps_t font_caps_true;
// extern const font_caps_t font_caps_false;

typedef uint8_t font_size_t;

typedef enum {
    FONT_TYPE_GFX_GLYPH,
    FONT_TYPE_ASCII,
    FONT_TYPE_BMP,
    FONT_TYPE_TTF,
} font_type_t;

typedef struct __font {
    font_type_t font_type;
    impl_t impl;
    font_caps_t can_scale;
    code_t (*draw_char)(struct __font *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        uint8_t c, color_t color, color_t *bg_color, font_size_t font_size);
    code_t (*draw_text)(struct __font *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
    size2_t (*measure_text)(struct __font *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size);
} font_t;


#if OS_CAPS(CORE_EVENTS)
extern event_t on_default_font_changed;
#endif

__decl_initializer__(fonts);


void font_set_default(font_t *font);
font_t *font_get_default();

bool font_caps_true(font_t *font);
bool font_caps_false(font_t *font);


#endif