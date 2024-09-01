#include "t3/gui/ascii_font.h"

#define _swap(a, b) { int16_t _t = a; a = b; b = _t; }


code_t ascii_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, uint8_t c, 
    color_t color, color_t *bg_color, uint8_t size) {
    ascii_font_t *self = (ascii_font_t *) font->impl;
    int8_t i, j;
    if ((x >= rect_width(&surface->rect)) || (y >= rect_height(&surface->rect))) {
        return CODE_OUT_OF_BOUNDS;
    }
    if (size < 1) size = 1;
    if ((c < ' ') || (c > '~'))
        c = '?';
    for (i = 0; i < 5; i++) {
        uint8_t line;
        line = self->font_data[(c - LCD_ASCII_OFFSET)*5 + i];
        for (j = 0; j < 7; j++, line >>= 1) {
            if (line & 0x01) {
                if (size == 1) surface->draw_px(surface, x+i, y+j, color);
                else          surface->fill_rect(surface, x+(i*size), y+(j*size), size, size, color);
            }
            else if (bg_color != NULL && !color_equals(*bg_color, color)) {
                if (size == 1) surface->draw_px(surface, x+i, y+j, *bg_color);
                else          surface->fill_rect(surface, x+i*size, y+j*size, size, size, *bg_color);
            }
        }
    }

    return CODE_SUCCESS;
}

code_t ascii_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char *text, 
    color_t color, color_t *bg_color, uint8_t size) {
    ascii_font_t *self = (ascii_font_t *) font->impl;
    uint8_t cursor_x, cursor_y;
    uint16_t textsize, i;
    cursor_x = x, cursor_y = y;
    textsize = strlen(text);
    for (i = 0; i < textsize; i++) {
        if(((cursor_x + size * 5) > rect_width(&surface->rect))) {
            if (surface->wrap_text == TEXT_WRAP_CHAR) {
                cursor_x = x;
                cursor_y = cursor_y + size * 7 + 3 ;
                if(cursor_y > surface->rect.br.y) cursor_y = surface->rect.br.y;
                if(text[i] == LCD_ASCII_OFFSET) {
                    continue;
                }
            // TODO: TEXT_WRAP_WORD
            } else {
                return CODE_TRUNCATED;
            }
        }
        ascii_font_draw_char(font, surface, cursor_x, cursor_y, text[i], color, bg_color, size);
        cursor_x = cursor_x + size * 6;
        if(cursor_x > surface->rect.br.x) {
            cursor_x = surface->rect.br.x;
        }
    }

    return CODE_SUCCESS;
}