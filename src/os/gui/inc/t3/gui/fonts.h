#pragma once


#include "t3/core.h"
#include "t3/text.h"
#include "t3/core/events.h"
#include "t3/math2d.h"
#include "t3/gui/color.h"
#include "t3/gui/drawing.h"
#include "t3/gui/fonts/font_family.h"
#include "t3/gui/fonts/font_id.h"


#if OS_CAPS(GUI_FONTS)

// #define DEFAULT_FONT_PTR &DEFAULT_FONT
// #define DEFAULT_FONT ascii_font
// #define DEFAULT_FONT_PTR &DEFAULT_FONT

#ifndef FONT_FAMILY_DEFAULT
#if FONT_FAMILY_COUNT == 0
#define FONT_FAMILY_DEFAULT NULL
#define FONT_FAMILY_ID_DEFAULT 0
// TODO: figure out why this warning is always triggered even when font families are included
// #warning "No font families are included in the build. Please enable at least one font family in the configuration."
#else
#define FONT_FAMILY_DEFAULT &font_family_list[0]
#define FONT_FAMILY_ID_DEFAULT ((font_family_id_t)0);
#endif
#endif

#ifndef FONT_DEFAULT
#if FONT_ID_COUNT == 0
#define FONT_DEFAULT NULL
#define FONT_ID_DEFAULT 0
// TODO: figure out why this warning is always triggered even when fontsare included
// #warning "No fonts are included in the build. Please enable at least one font in the configuration."
#else
#define FONT_DEFAULT &font_list[0]
#define FONT_ID_DEFAULT ((font_id_t)0);
#endif
#endif

#define DEFAULT_FONT_SIZE 12

typedef const struct __font_family font_family_t;
typedef const struct __font font_t;

typedef bool (*font_caps_t)(font_t *font);
typedef bool (*font_family_caps_t)(font_family_t *font_family);

// extern const font_caps_t font_caps_true;
// extern const font_caps_t font_caps_false;

typedef uint8_t font_size_t;

#define FONT_SIZE_INVALID 0x00

typedef enum {
    FONT_TYPE_GFX_GLYPH,
    FONT_TYPE_ASCII,
    FONT_TYPE_BMP,
    FONT_TYPE_TTF,
    FONT_TYPE_MCUFONT,
} font_type_t;

typedef enum {
    FONT_STYLE_NONE = 0,
    FONT_STYLE_BOLD = 1,
    FONT_STYLE_ITALIC = 2,
    FONT_STYLE_OBLIQUE = 4,
} font_style_t;

typedef const struct __font_family {
    debug_name()
    font_type_t font_type;
    font_family_id_t id;
    font_family_caps_t can_scale;
    code_t (*draw_char)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        char c, color_t color, color_t *bg_color, font_size_t font_size);
    code_t (*draw_text)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
    code_t (*draw_text_bounds)(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, 
        const char *text, text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing);
    size2_t (*measure_text)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size, len_t str_len);
    dim_t (*get_height)(font_t *font, font_size_t font_size);
    font_size_t (*get_font_size)(font_t *font, dim_t height);
    len_t font_count;
    bool fixed_size;
    text_encoding_t encoding;
    font_size_t *sizes;
    font_t **fonts;
} font_family_t;

typedef const struct __font {
    debug_name()
    font_type_t font_type;
    font_family_t *font_family;
    font_id_t id;
    impl_t impl;
    font_caps_t can_scale;
    code_t (*draw_char)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        char c, color_t color, color_t *bg_color, font_size_t font_size);
    code_t (*draw_text)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
    code_t (*draw_text_bounds)(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, 
        const char *text, text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing);
    size2_t (*measure_text)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size, len_t str_len);
    code_t (*draw_char16)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        char16_t c, color_t color, color_t *bg_color, font_size_t font_size);
    code_t (*draw_text16)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char16_t *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
    code_t (*draw_text_bounds16)(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, 
        const char16_t *text, text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing);
    size2_t (*measure_text16)(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char16_t *text, font_size_t font_size, len_t str_len);
    dim_t (*get_height)(font_t *font, font_size_t font_size);
    font_size_t (*get_font_size)(font_t *font, dim_t height);
} font_t;

extern font_t *default_font;
// #ifdef FONT_COUNT
// extern font_t *fonts[FONT_COUNT + 1];
// #else
// extern font_t **fonts;
// #endif

#if OS_CAPS(CORE_EVENTS)
extern event_t on_default_font_changed;
#endif

__decl_initializer__(fonts);

font_family_t *font_family_find(font_family_id_t id);
// returns the font with the exact given size, or NULL if not found
font_t *font_family_get_size(font_family_t *font_family, font_size_t size);
// returns the font with closest size to the given size
// if the size is not found, and the font family can scale, it will scale the font
font_t *font_family_find_size(font_family_t *font_family, font_size_t size);
code_t font_family_draw_char(font_family_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    char c, color_t color, color_t *bg_color, font_size_t font_size);
// TODO: get rid of bg_color from these calls? if user wants, can draw a background rectangle


code_t font_register(font_t *font);
// for use by startup tasks
void font_register_handler(void *args);
void font_set_default(font_t *font);
font_t *font_get_default();
font_size_t font_get_fixed_size(font_t *font);

code_t font_draw_char(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    char c, color_t color, color_t *bg_color, font_size_t font_size);
code_t font_draw_text(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
code_t font_draw_text_bounds(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, 
    const char *text, text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing);
code_t font_draw_char16(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    char16_t c, color_t color, color_t *bg_color, font_size_t font_size);
code_t font_draw_text16(font_t *self, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char16_t *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
code_t font_draw_text_bounds16(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, 
    const char16_t *text, text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing);
size2_t font_measure_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    char c, font_size_t font_size);
size2_t font_measure_char16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    uint16_t c, font_size_t font_size);
size2_t font_measure_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char *text, font_size_t font_size, len_t str_len);
size2_t font_measure_text16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char16_t *text, font_size_t font_size, len_t str_len);

bool font_caps_true(font_t *font);
bool font_caps_false(font_t *font);


#endif