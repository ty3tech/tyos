#include "t3/gui/ascii_font.h"
#include "t3/str.h"


#if OS_CAPS(GUI_ASCII_FONTS)


#define _swap(a, b) { int16_t _t = a; a = b; b = _t; }



code_t ascii_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, uint8_t c, 
    color_t color, color_t *bg_color, uint8_t font_size) {
    ascii_font_t *self = (ascii_font_t *) font->impl;
    int8_t i, j;
    if ((x >= rect2_width(&surface->rect)) || (y >= rect2_height(&surface->rect))) {
        return CODE_OUT_OF_BOUNDS;
    }
    if (font_size < 1) font_size = 1;
    if ((c < ' ') || (c > '~'))
        c = '?';
    for (i = 0; i < 5; i++) {
        uint8_t line;
        line = self->font_data[(c - LCD_ASCII_OFFSET)*5 + i];
        for (j = 0; j < 7; j++, line >>= 1) {
            if (line & 0x01) {
                if (font_size == 1) surface->draw_px(surface, x+i, y+j, color);
                else          surface->fill_rect(surface, x+(i*font_size), y+(j*font_size), font_size, font_size, color);
            }
            else if (bg_color != NULL && !color_equals(*bg_color, color)) {
                if (font_size == 1) surface->draw_px(surface, x+i, y+j, *bg_color);
                else          surface->fill_rect(surface, x+i*font_size, y+j*font_size, font_size, font_size, *bg_color);
            }
        }
    }

    return CODE_SUCCESS;
}

code_t ascii_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char *text, 
    color_t color, color_t *bg_color, uint8_t font_size, size2_t *out_size) {
    // ascii_font_t *self = (ascii_font_t *) font->impl;
    uint8_t cursor_x, cursor_y;
    uint16_t textsize, i;
    cursor_x = x, cursor_y = y;
    textsize = strlen(text);
    for (i = 0; i < textsize; i++) {
        if(((cursor_x + font_size * ASCII_FONT_CHAR_WIDTH) > rect2_width(&surface->rect))) {
            if (surface->wrap_text == TEXT_WRAP_CHAR) {
                cursor_x = x;
                cursor_y = cursor_y + (font_size * ASCII_FONT_CHAR_HEIGHT) + ASCII_FONT_LINE_SPACING;
                if(cursor_y > surface->rect.br.y) cursor_y = surface->rect.br.y;
                if(text[i] == LCD_ASCII_OFFSET) {
                    continue;
                }
            // TODO: TEXT_WRAP_WORD
            } else {
                if (out_size != NULL) {
                    *out_size = (size2_t){.width = cursor_x - x, .height = cursor_y - y};
                }
                return CODE_TRUNCATED;
            }
        }
        ascii_font_draw_char(font, surface, cursor_x, cursor_y, text[i], color, bg_color, font_size);
        cursor_x = cursor_x + (font_size * ASCII_FONT_CHAR_WIDTH);
        if(cursor_x > surface->rect.br.x) {
            cursor_x = surface->rect.br.x;
        }
    }

    if (out_size != NULL) {
        *out_size = (size2_t){.width = cursor_x - x, .height = (cursor_y + (font_size * 7 + 3)) - y};
    }
    return CODE_SUCCESS;
}

size2_t ascii_font_measure_text(struct __font *font, drawing_surface_t *surface, pt1_t x, pt1_t y, 
        const char *text, font_size_t font_size, len_t str_len) {
    // ascii_font_t *self = (ascii_font_t *) font->impl;
    text_wrap_t wrap = surface != NULL ? surface->wrap_text : TEXT_WRAP_NONE;
    uint8_t cursor_x, cursor_y;
    uint16_t textsize, i;
    cursor_x = x, cursor_y = y;
    textsize = str_len > 0 ? str_len : strlen(text);
    size2_t size = {0, 0};
    
    dim_t word_width = (font_size * ASCII_FONT_CHAR_WIDTH);

    // TODO: handle word wrapping. need to know the bounds of our parent region to properly do this...
    // if (wrap == TEXT_WRAP_WORD) {
    //     char *word_start = text;
    //     char *word_end = NULL;

    //     while (word_start < text + textsize) {
    //         if (word_start == NULL) {
    //             for (int j = i; j < textsize; j++) {
    //                 if (is_space(text[j])) {
    //                     word_start = &text[i];
    //                     break;
    //                 }
    //             }
    //         }
    //         if (word_end == NULL) {
    //             for (int j = (word_start - text); j < textsize; j++) {
    //                 if (is_space(text[j])) {
    //                     word_end = &text[j];
    //                     break;
    //                 }
    //             }
    //             if (word_end == NULL) {
    //                 word_end = &text[textsize];
    //             }
    //         }
            
    //         word_width = (word_end - word_start) * (font_size * ASCII_FONT_CHAR_WIDTH);
    //         if (surface != NULL && ((cursor_x + word_width) > rect2_width(&surface->rect))) {
    //             cursor_x = x;
    //             cursor_y = cursor_y + (font_size * ASCII_FONT_CHAR_HEIGHT) + ASCII_FONT_LINE_SPACING;
    //             if(cursor_y > surface->rect.br.y) {
    //                 cursor_y = surface->rect.br.y;
    //             }
    //         } else {
    //         }
    //         cursor_x += word_width;
    //         word_start = word_end;
    //         word_end = NULL;
    //     }
    // }
    
    for (i = 0; i < textsize; i++) {
        if (surface != NULL && ((cursor_x + (font_size * ASCII_FONT_CHAR_WIDTH)) > rect2_width(&surface->rect))) {
            if (wrap == TEXT_WRAP_CHAR) {
                cursor_x = x;
                cursor_y = cursor_y + (font_size * ASCII_FONT_CHAR_HEIGHT) + ASCII_FONT_LINE_SPACING;
                if(cursor_y > surface->rect.br.y) {
                    cursor_y = surface->rect.br.y;
                }
                // if(text[i] == LCD_ASCII_OFFSET) {
                //     continue;
                // }
                // TODO: TEXT_WRAP_WORD
                // size.width = cursor_x - x;
                // size.height = (cursor_y + ((font_size * ASCII_FONT_CHAR_HEIGHT) + ASCII_FONT_LINE_SPACING)) - y;
                // return size;
            } else {
                // size.width = cursor_x - x;
                // size.height = (cursor_y + ((font_size * ASCII_FONT_CHAR_HEIGHT) + ASCII_FONT_LINE_SPACING)) - y;
                // return size;
            }
        }
        cursor_x = cursor_x + (font_size * ASCII_FONT_CHAR_WIDTH);
        if (surface != NULL && cursor_x > surface->rect.br.x) {
            cursor_x = surface->rect.br.x;
        }
    }
    size.width = cursor_x - x;
    size.height = (cursor_y + (font_size * ASCII_FONT_CHAR_HEIGHT + 3)) - y;
    return size;
}

dim_t ascii_font_get_height(struct __font *font, font_size_t font_size) {
    return font_size * 7 + 3;
}

font_size_t ascii_font_get_size(struct __font *font, dim_t height) {
    if (height < 10) return 1;
    
    divmodu32_result_t divmod = divmodu32(height - 3, 7);
    font_size_t font_size = divmod.quotient;
    if (divmod.remainder > 3) font_size++;
    return font_size;
}

#endif