#pragma once


#include "t3/gui/fonts.h"


#if OS_CAPS(GUI_MCU_FONTS)

bool mcu_font_family_can_scale(font_family_t *font_family);
bool mcu_font_can_scale(font_t *font);
code_t mcu_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, char c, 
color_t color, color_t *bg_color, font_size_t font_size);
code_t mcu_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char *text, 
    color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
code_t mcu_font_draw_text_bounds(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, const char *text, 
    text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing);
size2_t mcu_font_measure_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size, len_t str_len);
dim_t mcu_font_get_height(font_t *font, font_size_t font_size);
code_t mcu_font_draw_char16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, char16_t c, 
    color_t color, color_t *bg_color, font_size_t font_size);
code_t mcu_font_draw_text16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char16_t *text, 
    color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
code_t mcu_font_draw_text_bounds16(font_t *font, drawing_surface_t *surface, bounds2_t *bounds, const char16_t *text, 
    text_wrap_t wrap, color_t color, color_t *bg_color, font_size_t font_size, dim_t line_spacing);
size2_t mcu_font_measure_text16(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char16_t *text, font_size_t font_size, len_t str_len);
dim_t mcu_font_get_height(font_t *font, font_size_t font_size);
font_size_t mcu_font_get_size(font_t *font, dim_t height);
code_t mcu_font_get_char_bounds(font_t *font, char16_t c, font_size_t font_size, bounds2_t *out_bounds);
code_t mcu_font_get_char_rect(font_t *font, char16_t c, font_size_t font_size, rect2_t *out_rect);

#endif