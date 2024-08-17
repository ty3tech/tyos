#include "t3/gui/gfx_font.h"
#include "t3/gui/drawing.h"
#include "t3/gui/color.h"



code_t gfx_font_draw_char(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, uint8_t c, color_t color, color_t bg,  uint8_t size) {
    gfx_font_t *self = (gfx_font_t *) font->impl;

    gfx_glyph_t *glyph = self->glyph + c;
    uint8_t *bitmap = self->bitmap;
    c -= (uint8_t) (self->first);

    uint16_t bo = glyph->bitmapOffset;
    uint8_t w   = glyph->width, h = glyph->height;
    int8_t xo   = glyph->xOffset, yo = glyph->yOffset;
    uint8_t xx, yy, bits = 0, abit = 0;
    int16_t xo16 = 0, yo16 = 0;

    if (size > 1) {
        xo16 = xo;
        yo16 = yo;
    }

    for (yy = 0; yy < h; yy++) {
        for (xx = 0; xx < w; xx++) {
        if (!(abit++ & 7)) {
            bits = bitmap[bo++];
        }
        if (bits & 0x80) {
            if (size == 1) {
                surface->draw_px(surface, x + xo + xx, y + yo + yy, color);
                // canvas_draw_px(self, x+xo+xx, y+yo+yy,color);
            } else {
                surface->fill_rect(surface, x+(xo16+xx)*size, y+(yo16+yy)*size, size, size, color);
                // canvas_fill_rect(self, x+(xo16+xx)*size,y+(yo16+yy)*size,size,size,color);
            }
        }
            bits <<= 1;
        } 
    }
}

code_t gfx_font_draw_text(font_t *font, drawing_surface_t *surface, pt1_t x, pt1_t y, const char *text, color_t color, color_t bg,  uint8_t size) {
    gfx_font_t *self = (gfx_font_t *) font->impl;
    
    uint8_t cursor_x, cursor_y, first_char, last_char;
    uint16_t textlen, i;

    cursor_x = x, cursor_y = y;
    first_char = self->first;
    last_char  = self->last;
    textlen    = strlen(text);

    for (i = 0; i < textlen; i++) {
        uint8_t c = text[i];
        if (c<first_char || c>last_char) {
            continue;
        }

        gfx_glyph_t *glyph = &(self->glyph[c-first_char]);
        uint8_t w = glyph->width, h = glyph->height;

        if ((w > 0) && (h > 0)) { // bitmap available
            int16_t xo = glyph->xOffset;
            if(surface->wrap_text && ((cursor_x + size * (xo + w)) > rect_width(&surface->rect))) {
                cursor_x = x;
                cursor_y += (int16_t)size * self->yadvance;
            }
            gfx_font_draw_char(font, surface, cursor_x, cursor_y, c, color, bg, size);
        }
        cursor_x += glyph->xAdvance * (int16_t)size;
    }
}