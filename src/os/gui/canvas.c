// https://github.com/bablokb/pico-st7735/tree/main

#include "t3/gui/canvas.h"


// --------------------------------------------------------------------------
// ST7735-library (implementation)
//
// This code should be portable and not PIC-specific.
// Hardware-specific implementations (e.g. #defines for 
// functions like spiwrite() or tft_dc_low()) are in hw.h
//
// Author: Bernhard Bablok
//
// The code is based on work from Gavin Lyons, see
// https://github.com/gavinlyonsrepo/pic_16F18346_projects
//
// https://github.com/bablokb/pic-st7735
// --------------------------------------------------------------------------

#include <stdint.h>
#include <stdlib.h>
#include "t3/gui/canvas.h"

#if defined(TFT_ENABLE_TEXT) && ! defined(TFT_ENABLE_FONTS)
#include "t3/gui/fonts.h"
#endif

// internal state (TODO: put into structure and pass as arg to allow
// more than a single display)
// bool _wrap = true;
// uint8_t _colstart = 0, _rowstart = 0, _tft_type, _rotation = 0, _xstart = 0, _ystart = 0;

// // we keept this public
// uint8_t tft_width = 128, tft_height = 160;

// // because of code compatibilty
// #define _width         tft_width
// #define _height        tft_height

#define _swap(a, b) { int16_t _t = a; a = b; b = _t; }


// DRAWING_SURFACE
void drawing_surface_init(drawing_surface_t *self, rect2_t rect, color_mode_t color_mode,
    code_t (*draw_px)(drawing_surface_t *self, pt1_t x, pt1_t y, color_t color),
    code_t (*fill_rect)(drawing_surface_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color)) {
    self->rect = rect;
    self->color_mode = color_mode;
    self->impl = NULL;
    self->draw_px = draw_px;
    self->fill_rect = fill_rect;
}




// CANVAS
void canvas_init(canvas_t *self, drawing_surface_t *surface) {
    canvas_set_surface(self, surface);
}

// void canvas_set_pixel(canvas_t *canvas, px_t position, color_t color) {
// }

void canvas_set_surface(canvas_t *self, drawing_surface_t *surface) {
    self->surface = surface;
}

void canvas_draw_px(canvas_t *self, pt1_t x, pt1_t y, color_t color) {
    if (self->surface != NULL) {
        self->surface->draw_px(self->surface, x, y, color);
    }
}

void canvas_fill_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    if (self->surface == NULL) return;

    self->surface->fill_rect(self->surface, x, y, w, h, color);
}

void canvas_fill(canvas_t *self, color_t color) {
    if (self->surface == NULL) return;

    canvas_fill_rect(self, 0, 0, rect_width(&self->surface->rect), rect_height(&self->surface->rect), color);
}

void canvas_draw_hline(canvas_t *self, pt1_t x, pt1_t y, dim_t w, color_t color) {
    if (self->surface == NULL) return;

    // dim_t width = rect_width(&self->surface->rect);
    // if((x >= self->surface->rect.br.x) || (y >= self->surface->rect.tl.y))
    //     return;
    // if((x + w - 1) >= width)
    //     w = width - x;

    self->surface->fill_rect(self->surface, x, y, w, 1, color);
}

void canvas_draw_vline(canvas_t *self, pt1_t x, pt1_t y, dim_t h, color_t color){
    if (self->surface == NULL) return;
    

    // dim_t height = rect_height(&self->surface->rect);

    // if((x >= _width) || (y >= _height))
    //     return;
    // if((y + h - 1) >= _height)
    //     h = _height - y;

    self->surface->fill_rect(self->surface, x, y, 1, h, color);
    // hi = color >> 8; lo = color;
    // setAddrWindow(x, y, x, y + h - 1);
    // tft_dc_high();
    // tft_cs_low();
    // while (h--) {
    //     spiwrite(hi);
    //     spiwrite(lo);
    // }
    // tft_cs_high() ; 
}

// void canvas_fill_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
//     if (self->surface == NULL) return;
    
//     self->surface->fill_rect(self->surface, x, y, w, h, color);
    
// //   int16_t i;
// //   for (i = x; i < x + w; i++) {
// //     canvas_draw_vline(self, i, y, h, color);
// //   }
// }


#if defined TFT_ENABLE_SHAPES
void canvas_draw_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color) {
    if (self->surface == NULL) return;

    pt1_t f, ddF_x, ddF_y, x, y;
    f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    canvas_draw_px(self, x0  , y0 + r, color);
    canvas_draw_px(self, x0  , y0 - r, color);
    canvas_draw_px(self, x0+r, y0    , color);
    canvas_draw_px(self, x0-r, y0    , color);
    while (x < y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;
        ddF_x += 2;
        f += ddF_x;
        canvas_draw_px(self, x0 + x, y0 + y, color);
        canvas_draw_px(self, x0 - x, y0 + y, color);
        canvas_draw_px(self, x0 + x, y0 - y, color);
        canvas_draw_px(self, x0 - x, y0 - y, color);
        canvas_draw_px(self, x0 + y, y0 + x, color);
        canvas_draw_px(self, x0 - y, y0 + x, color);
        canvas_draw_px(self, x0 + y, y0 - x, color);
        canvas_draw_px(self, x0 - y, y0 - x, color);
    }
}

static void __canvas_draw_corner(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, uint8_t cornername, color_t color) {
    if (self->surface == NULL) return;

    pt1_t f, ddF_x, ddF_y, x, y;
    f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    while (x<y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f     += ddF_y;
        }
        x++;
        ddF_x += 2;
        f     += ddF_x;
        if (cornername & 0x4) {
            canvas_draw_px(self, x0 + x, y0 + y, color);
            canvas_draw_px(self, x0 + y, y0 + x, color);
        }
        if (cornername & 0x2) {
            canvas_draw_px(self, x0 + x, y0 - y, color);
            canvas_draw_px(self, x0 + y, y0 - x, color);
        }
        if (cornername & 0x8) {
            canvas_draw_px(self, x0 - y, y0 + x, color);
            canvas_draw_px(self, x0 - x, y0 + y, color);
        }
        if (cornername & 0x1) {
            canvas_draw_px(self, x0 - y, y0 - x, color);
            canvas_draw_px(self, x0 - x, y0 - y, color);
        }
    }
}

static void __canvas_fill_corner(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, uint8_t cornername, int16_t delta, color_t color) {
    if (self->surface == NULL) return;
        
    pt1_t f, ddF_x, ddF_y, x, y;
    f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    while (x<y) {
        if (f >= 0) {
            y--;
            ddF_y += 2;
            f     += ddF_y;
        }
        x++;
        ddF_x += 2;
        f     += ddF_x;

        if (cornername & 0x1) {
            canvas_draw_vline(self, x0+x, y0-y, 2*y+1+delta, color);
            canvas_draw_vline(self, x0+y, y0-x, 2*x+1+delta, color);
        }
        if (cornername & 0x2) {
            canvas_draw_vline(self, x0-x, y0-y, 2*y+1+delta, color);
            canvas_draw_vline(self, x0-y, y0-x, 2*x+1+delta, color);
        }
    }
}

void canvas_fill_circle(canvas_t *self, pt1_t x0, pt1_t y0, dim_t r, color_t color) {
    if (self->surface == NULL) return;
    
    canvas_draw_vline(self, x0, y0 - r, 2 * r + 1, color);
    __canvas_fill_corner(self, x0, y0, r, 3, 0, color);
}

void canvas_draw_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    if (self->surface == NULL) return;

    canvas_draw_hline(self, x, y, w, color);
    canvas_draw_hline(self, x, y + h - 1, w, color);
    canvas_draw_vline(self, x, y, h, color);
    canvas_draw_vline(self, x + w - 1, y, h, color);
}

void canvas_draw_line(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, color_t color) {
    if (self->surface == NULL) return;

    int16_t steep, dx, dy, err, ystep;
    steep = abs(y1 - y0) > abs(x1 - x0);
    if (steep) {
        _swap(x0,y0);
        _swap(x1,y1);
    }
    if (x0 > x1) {
        _swap(x0,x1);
        _swap(y0,y1);
    }
    dx = x1 - x0;
    dy = abs(y1-y0);

    err = dx / 2;
    if (y0 < y1) {
        ystep = 1;
    } else {
        ystep = -1;
    }

    for (; x0<=x1; x0++) {
        if (steep) {
            canvas_draw_px(self, y0, x0, color);
        } else {
            canvas_draw_px(self, x0, y0, color);
        }
        err -= dy;
        if (err < 0) {
            y0 += ystep;
            err += dx;
        }
    }
}

void canvas_draw_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color) {
    if (self->surface == NULL) return;

    canvas_draw_hline(self, x+r  , y    , w-2*r, color);
    canvas_draw_hline(self, x+r  , y+h-1, w-2*r, color);
    canvas_draw_vline(self, x    , y+r  , h-2*r, color);
    canvas_draw_vline(self, x+w-1, y+r  , h-2*r, color);
    __canvas_draw_corner(self, x+r    , y+r    , r, 1, color);
    __canvas_draw_corner(self, x+w-r-1, y+r    , r, 2, color);
    __canvas_draw_corner(self, x+w-r-1, y+h-r-1, r, 4, color);
    __canvas_draw_corner(self, x+r    , y+h-r-1, r, 8, color);
}

void canvas_fill_round_rect(canvas_t *self, pt1_t x, pt1_t y, dim_t w, dim_t h, dim_t r, color_t color) {
    if (self->surface == NULL) return;

    canvas_fill_rect(self, x+r, y, w-2*r, h, color);
    __canvas_fill_corner(self, x+w-r-1, y+r, r, 1, h-2*r-1, color);
    __canvas_fill_corner(self, x+r    , y+r, r, 2, h-2*r-1, color);
}

void canvas_draw_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color) {
    if (self->surface == NULL) return;

    canvas_draw_line(self, x0, y0, x1, y1, color);
    canvas_draw_line(self, x1, y1, x2, y2, color);
    canvas_draw_line(self, x2, y2, x0, y0, color);
}

void canvas_fill_triangle(canvas_t *self, pt1_t x0, pt1_t y0, pt1_t x1, pt1_t y1, pt1_t x2, pt1_t y2, color_t color) {
    if (self->surface == NULL) return;

    int16_t a, b, y, last, dx01, dy01, dx02, dy02, dx12, dy12, sa, sb;
    // Sort coordinates by Y order (y2 >= y1 >= y0)
    if (y0 > y1) {
        _swap(y0, y1); _swap(x0, x1);
    }
    if (y1 > y2) {
        _swap(y2, y1); _swap(x2, x1);
    }
    if (y0 > y1) {
        _swap(y0, y1); _swap(x0, x1);
    }
    if (y0 == y2) { 
        a = b = x0;
        if(x1 < a)      a = x1;
        else if(x1 > b) b = x1;
        if(x2 < a)      a = x2;
        else if(x2 > b) b = x2;
        canvas_draw_hline(self, a, y0, b-a+1, color);
        return;
    }
        dx01 = x1 - x0;
        dy01 = y1 - y0;
        dx02 = x2 - x0;
        dy02 = y2 - y0;
        dx12 = x2 - x1;
        dy12 = y2 - y1;
        sa   = 0;
        sb   = 0;
    if (y1 == y2) last = y1;   
    else         last = y1-1; 
    for (y=y0; y<=last; y++) {
        a   = x0 + sa / dy01;
        b   = x0 + sb / dy02;
        sa += dx01;
        sb += dx02;
        if(a > b) _swap(a,b);
        canvas_draw_hline(self, a, y, b - a + 1, color);
    }

    sa = dx12 * (y - y1);
    sb = dx02 * (y - y0);
    for (; y<=y2; y++) {
        a   = x1 + sa / dy12;
        b   = x0 + sb / dy02;
        sa += dx12;
        sb += dx02;
        if(a > b) _swap(a,b);
        canvas_draw_hline(self, a, y, b-a+1, color);
    }
}
#endif

#if defined(TFT_ENABLE_TEXT)

void setTextWrap(bool w){
    _wrap = w;
}

#if !defined TFT_ENABLE_FONTS
// Draw a single text character to screen
void drawChar(canvas_t *self, pt1_t x, pt1_t y, uint8_t c, color_t color, color_t bg,  uint8_t size) {
    if (self->surface == NULL) return;
        
    int8_t i, j;
    if((x >= self->surface->rect.br.x) || (y >= self->surface->rect.br.y)) {
        return;
    }
    if(size < 1) size = 1;
    if((c < ' ') || (c > '~'))
        c = '?';
    for(i=0; i<5; i++ ) {
        uint8_t line;
        line = Font[(c - LCD_ASCII_OFFSET)*5 + i];
        for(j=0; j<7; j++, line >>= 1) {
        if(line & 0x01) {
            if(size == 1) canvas_draw_px(self, x+i, y+j, color);
            else          canvas_fill_rect(self, x+(i*size), y+(j*size), size, size, color);
        }
        else if(bg != color) {
            if(size == 1) canvas_draw_px(self, x+i, y+j, bg);
            else          canvas_fill_rect(self, x+i*size, y+j*size, size, size, bg);
            }
        }
    }
}

// Draw text character array to screen
void drawText(uint8_t x, uint8_t y, const char *_text, uint16_t color, uint16_t bg, uint8_t size) {
  uint8_t cursor_x, cursor_y;
  uint16_t textsize, i;
  cursor_x = x, cursor_y = y;
  textsize = strlen(_text);
  for(i = 0; i < textsize; i++){
    if(_wrap && ((cursor_x + size * 5) > _width)) {
      cursor_x = 0;
      cursor_y = cursor_y + size * 7 + 3 ;
      if(cursor_y > _height) cursor_y = _height;
      if(_text[i] == LCD_ASCII_OFFSET) {
        continue;
      }
    }
    drawChar(cursor_x, cursor_y, _text[i], color, bg, size);
    cursor_x = cursor_x + size * 6;
    if(cursor_x > _width) {
      cursor_x = _width;
    }
  }
}
#endif
#endif



#ifdef TFT_EMABLE_FONTS
// Draw text character array to screen
void drawText(uint8_t x, uint8_t y, const char *_text,
                         uint16_t color, uint16_t bg, uint8_t size) {
  uint8_t cursor_x, cursor_y, first_char, last_char;
  uint16_t textlen, i;

  cursor_x = x, cursor_y = y;
  first_char = _gfxFont->first;
  last_char  = _gfxFont->last;
  textlen    = strlen(_text);

  for(i = 0; i < textlen; i++){
    uint8_t c = _text[i];
    if (c<first_char || c>last_char) {
      continue;
    }

    GFXglyph *glyph = &(_gfxFont->glyph[c-first_char]);
    uint8_t w = glyph->width, h = glyph->height;

    if((w > 0) && (h > 0)) { // bitmap available
      int16_t xo = glyph->xOffset;
      if(_wrap && ((cursor_x + size * (xo + w)) > _width)) {
        cursor_x = 0;
        cursor_y += (int16_t)size * _gfxFont->yAdvance;
      }
      drawChar(cursor_x,cursor_y,c,color,bg,size);
    }
    cursor_x += glyph->xAdvance * (int16_t)size;
  }
}

void drawChar(uint8_t x, uint8_t y, uint8_t c, uint16_t color,
              uint16_t bg,  uint8_t size) {
  c -= (uint8_t) (_gfxFont->first);
  GFXglyph *glyph = _gfxFont->glyph + c;
  uint8_t *bitmap = _gfxFont->bitmap;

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
          canvas_draw_px(self, x+xo+xx, y+yo+yy,color);
        } else {
          canvas_fill_rect(self, x+(xo16+xx)*size,y+(yo16+yy)*size,size,size,color);
        }
      }
      bits <<= 1;
    } 
  }
}
#endif

// ------ not functional yet ----------------------------------------------
// needs fat-library

#if defined TFT_ENABLE_BMP

#ifndef pixel_buffer
  #define pixel_buffer  10
#endif

bool bmpDraw(int8_t x, int8_t y, int8_t *bmpname) {
  bool ec = 0, padding = 0;
  int8_t bmpdata[pixel_buffer * 3],
       planes, depth, r, g, b, col, row;
  int16 i, buffer = pixel_buffer * 3, format, bmpHeight, bmpWidth, color;
  int32 offset, compression, bmp_size, row_size, padding_factor;
  if((x >= _width) || (y >= _height))
    return false;
  if(fat16_open_file(bmpname) != 0)
    return false;
  ec |= sdcard_read_byte(address_pointer + 1, &format);
  format <<= 8;
  ec |= sdcard_read_byte(address_pointer, &format);
  if(format != 0x4D42)                           // BMP file format signature
    return false;                                // Return error
  ec |= sdcard_read_byte(address_pointer + 0x0D, &offset);
  offset <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x0C, &offset);
  offset <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x0B, &offset);
  offset <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x0A, &offset);
  ec |= sdcard_read_byte(address_pointer + 0x13, &bmpWidth);
  bmpWidth <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x12, &bmpWidth);
  ec |= sdcard_read_byte(address_pointer + 0x17, &bmpHeight);
  bmpHeight <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x16, &bmpHeight);
  ec |= sdcard_read_byte(address_pointer + 0x1A, &planes);
  ec |= sdcard_read_byte(address_pointer + 0x1C, &depth);
  ec |= sdcard_read_byte(address_pointer + 0x21, &compression);
  compression <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x20, &compression);
  compression <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x1f, &compression);
  compression <<= 8;
  ec |= sdcard_read_byte(address_pointer + 0x1e, &compression);
  if(ec != 0 || compression != 0 || depth != 24 || planes != 1)
    return false;
  bmp_size = file_size - offset;            // bmp_size: BMP image raw size
  row_size = bmp_size / bmpHeight;          // row_size: number of bytes per row
  if((x + bmpWidth  - 1) >=  _width) {      // _width is the TFT screen width
    bmpWidth = _width  - x;
    padding = 1;           //Padding = 1 ==> only upper left part will be displayed
    padding_factor = bmpWidth / pixel_buffer;
    if(bmpWidth % pixel_buffer)
      padding_factor++;
    padding_factor *= buffer;
  }
  if((y + bmpHeight - 1) >= _height) {       // _height is the TFT screen height
    offset += row_size * (bmpHeight - _height + y);  // Only upper part will be displayed
    bmpHeight = _height - y;
  }
  file_pointer     = offset;
  address_pointer += offset;
  i = buffer;
  if(_tft_type != 2){
  // Change row address order
    write_command(ST7735_MADCTL);
    if(_tft_type == 0)
      write_data(0x48);
    if(_tft_type == 1)
      write_data(0x40);
  }
  setAddrWindow(x , y, x + bmpWidth - 1, y + bmpHeight - 1);
  for(row = 0; row < bmpHeight; row++){
    for(col = 0; col < bmpWidth; col++){
      if(i >= buffer){
        i = 0;
        fat16_read_data(buffer, bmpdata);
      }
      b = bmpdata[i++];
      g = bmpdata[i++];
      r = bmpdata[i++];
      color = Color565(r, g, b);
      display_push_color(color);
    }
    if(padding == 1){
      i = buffer;
      file_pointer    += row_size - padding_factor;
      address_pointer += row_size - padding_factor;
    }
  }
  if(_tft_type != 2){
  // Return row address order as it was
    write_command(ST7735_MADCTL);
    if(_tft_type == 0)
      write_data(0xC8);
    if(_tft_type == 1)
      write_data(0xC0);
  }
  // Good BMP
  return true;
}
#endif