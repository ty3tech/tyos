#pragma once

#include "t3/gui/gfx_font.h"
#include "t3/gui/font.h"


#if OS_CAPS(GUI_GFX_FONTS)
#if OS_CAPS(GUI_FONTS_%FONT_NAME%)

const gfx_glyph_t __%font_name%_glyph[] = {
    %FONT_GLYPHS%
};

const uint8_t __%font_name%_bmp[] = {
    %FONT_BMP%
};

const gfx_font_t __%font_name% = {
    .bitmap = (uint8_t*)__%font_name%_bmp,
    .glyph = (gfx_glyph_t*)__%font_name%_glyph, 
    .first = %FIRST_CHAR%, 
    .last = %LAST_CHAR%, 
    .yadvance = %Y_ADVANCE%,
    .atlas_width = %ATLAS_WIDTH%,
    .atlas_height = %ATLAS_HEIGHT%,
    .is_rotated = %IS_ROTATED%,
    .subset = %FONT_SUBSET%
};

font_t %font_name%_font = {
    .font_type = FONT_TYPE_GFX_GLYPH,
    .can_scale = font_caps_false,
    .draw_char = gfx_font_draw_char,
    .draw_text = gfx_font_draw_text,
    .measure_text = gfx_font_measure_text,
    .get_height = gfx_font_get_height,
    .get_font_size = gfx_font_get_size,
    .impl = (void *)&__%font_name%
};

// Apprx. %FONT_BYTES% bytes


__initializer__(%font_name%_font,
    font_register(&%font_name%_font);
)

#endif
#endif
