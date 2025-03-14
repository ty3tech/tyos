#pragma once


#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/math2d.h"
#include "t3/gui/color.h"
#include "t3/gui/drawing.h"


#if OS_CAPS(GUI_FONTS)

#define DEFAULT_FONT (default_font == NULL ? fonts[0] : default_font)
// #define DEFAULT_FONT_PTR &DEFAULT_FONT
// #define DEFAULT_FONT ascii_font
// #define DEFAULT_FONT_PTR &DEFAULT_FONT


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
    dim_t (*get_height)(struct __font *font, font_size_t font_size);
    font_size_t (*get_font_size)(struct __font *font, dim_t height);
} font_t;

extern font_t *default_font;
#ifdef FONT_COUNT
extern font_t *fonts[FONT_COUNT + 1];
#else
extern font_t **fonts;
#endif

#if OS_CAPS(CORE_EVENTS)
extern event_t on_default_font_changed;
#endif

__decl_initializer__(fonts);

code_t font_register(font_t *font);
void font_set_default(font_t *font);
font_t *font_get_default();

bool font_caps_true(font_t *font);
bool font_caps_false(font_t *font);


#endif