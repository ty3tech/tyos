#pragma once


#include "t3/core.h"
#include "t3/gui/fonts.h"


#if OS_CAPS(GUI_GFX_FONTS)


/// Font data stored PER GLYPH
typedef struct {
    uint16_t bitmapOffset; ///< Pointer into GFXfont->bitmap
    uint8_t width;         ///< Bitmap dimensions in pixels
    uint8_t height;        ///< Bitmap dimensions in pixels
    uint8_t xAdvance;      ///< Distance to advance cursor (x axis)
    int8_t xOffset;        ///< X dist from cursor pos to UL corner
    int8_t yOffset;        ///< Y dist from cursor pos to UL corner
    uint8_t yadvance;    ///< Newline distance (y axis)
} gfx_glyph_t;

/// Data stored for FONT AS A WHOLE
typedef struct {
    uint8_t *bitmap;     ///< Glyph bitmaps, concatenated
    gfx_glyph_t *glyph;     ///< Glyph array
    uint16_t atlas_width; ///< Bitmap dimensions in pixels
    uint16_t atlas_height;///< Bitmap dimensions in pixels
    uint16_t first;      ///< ASCII extents (first char)
    uint16_t last;       ///< ASCII extents (last char)
    uint8_t yadvance;    ///< Newline distance (y axis)
    bool is_rotated; ///< true if the font is rotated
    const char *subset;  ///< subset of chars in the font
} gfx_font_t;


// font_t *gfx_font_mono_oblique_12pt_7b();
code_t gfx_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    uint8_t c, color_t color, color_t *bg_color, font_size_t font_size);
code_t gfx_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
    const char *text, color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
size2_t gfx_font_measure_text(struct __font *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size, len_t str_len);
dim_t gfx_font_get_height(struct __font *font, font_size_t font_size);
font_size_t gfx_font_get_size(struct __font *font, dim_t height);

#endif