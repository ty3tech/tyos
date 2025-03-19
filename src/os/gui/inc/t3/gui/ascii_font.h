#pragma once


#include "t3/gui/fonts.h"


#if OS_CAPS(GUI_ASCII_FONTS)


#define LCD_ASCII_OFFSET 0x20 //0x20, ASCII character for Space, The font table starts with this character
#define ASCII_FONT_CHAR_WIDTH 6
#define ASCII_FONT_CHAR_HEIGHT 7
#define ASCII_FONT_LINE_SPACING 3


typedef struct {
    const char *font_data;
    const char offset;
} ascii_font_t;




code_t ascii_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, uint8_t c, 
    color_t color, color_t *bg_color, font_size_t font_size);
code_t ascii_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char *text, 
    color_t color, color_t *bg_color, font_size_t font_size, size2_t *out_size);
size2_t ascii_font_measure_text(struct __font *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size, len_t str_len);
dim_t ascii_font_get_height(struct __font *font, font_size_t font_size);
font_size_t ascii_font_get_size(struct __font *font, dim_t height);


#endif