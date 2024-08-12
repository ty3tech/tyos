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
#include "t3/ic/displays/st7735.h"

#if defined(TFT_ENABLE_TEXT) && ! defined(TFT_ENABLE_FONTS)
#include "t3/gui/fonts.h"
#endif

// internal state (TODO: put into structure and pass as arg to allow
// more than a single display)
// bool _wrap = true;
// uint8_t _colstart = 0, _rowstart = 0, _tft_type, _rotation = 0, _xstart = 0, _ystart = 0;

// we keept this public
// uint8_t tft_width = 128, tft_height = 160;

// because of code compatibilty
// #define _width         tft_width
// #define _height        tft_height



// Write an SPI command
static void __st7735_write_cmd(display_t *display, byte_t cmd) {
    st7735_t *self = (st7735_t *)display->impl;
    self->dc->value.set(self->dc, 0);
    self->cs->value.set(self->cs, 0);
    display->io->write(display->io, cmd, 1);
    self->cs->value.set(self->cs, 1);  
}

// Write SPI data
static void __st7735_write_data(display_t *display, byte_t *data, len_t len) {
    st7735_t *self = (st7735_t *)display->impl;
    self->dc->value.set(self->dc, 1);
    self->cs->value.set(self->cs, 0);
    display->io->write(display->io, data, len); 
    self->cs->value.set(self->cs, 1);
}

static void __st7735_write_byte(display_t *display, byte_t data) {
    __st7735_write_data(display, &data, 1);
}

static void __st7735_init_cmd_generic(st7735_t *self) {
    __st7735_write_cmd(self, ST7735_SWRESET);
    __delay_ms(50);
    __st7735_write_cmd(&self->base, ST7735_SLPOUT);
    __delay_ms(250);
    __delay_ms(250);
    __st7735_write_cmd(&self->base, ST7735_COLMOD);
    __st7735_write_byte(&self->base, 0x05);
    __delay_ms(10);
    __st7735_write_cmd(&self->base, ST7735_FRMCTR1);
    __st7735_write_byte(&self->base, 0x00);
    __st7735_write_byte(&self->base, 0x06);
    __st7735_write_byte(&self->base, 0x03);
    __delay_ms(10);
    __st7735_write_cmd(&self->base, ST7735_MADCTL);
    __st7735_write_byte(&self->base, 0x08);
    __st7735_write_cmd(&self->base, ST7735_DISSET5);
    __st7735_write_byte(&self->base, 0x15);
    __st7735_write_byte(&self->base, 0x02);
    __st7735_write_cmd(&self->base, ST7735_INVCTR);
    __st7735_write_byte(&self->base, 0x00);
    __st7735_write_cmd(&self->base, ST7735_PWCTR1);
    __st7735_write_byte(&self->base, 0x02);
    __st7735_write_byte(&self->base, 0x70);
    __delay_ms(10);
    __st7735_write_cmd(&self->base, ST7735_PWCTR2);
    __st7735_write_byte(&self->base, 0x05);
    __st7735_write_cmd(&self->base, ST7735_PWCTR3);
    __st7735_write_byte(&self->base, 0x01);
    __st7735_write_byte(&self->base, 0x02);
    __st7735_write_cmd(&self->base, ST7735_VMCTR1);
    __st7735_write_byte(&self->base, 0x3C);
    __st7735_write_byte(&self->base, 0x38);
    __delay_ms(10);
    __st7735_write_cmd(&self->base, ST7735_PWCTR6);
    __st7735_write_byte(&self->base, 0x11);
    __st7735_write_byte(&self->base, 0x15);
    __st7735_write_cmd(&self->base, ST7735_GMCTRP1);
    __st7735_write_byte(&self->base, 0x09); __st7735_write_byte(&self->base, 0x16); __st7735_write_byte(&self->base, 0x09); __st7735_write_byte(&self->base, 0x20);
    __st7735_write_byte(&self->base, 0x21); __st7735_write_byte(&self->base, 0x1B); __st7735_write_byte(&self->base, 0x13); __st7735_write_byte(&self->base, 0x19);
    __st7735_write_byte(&self->base, 0x17); __st7735_write_byte(&self->base, 0x15); __st7735_write_byte(&self->base, 0x1E); __st7735_write_byte(&self->base, 0x2B);
    __st7735_write_byte(&self->base, 0x04); __st7735_write_byte(&self->base, 0x05); __st7735_write_byte(&self->base, 0x02); __st7735_write_byte(&self->base, 0x0E);
    __st7735_write_cmd(&self->base, ST7735_GMCTRN1);
    __st7735_write_byte(&self->base, 0x0B); __st7735_write_byte(&self->base, 0x14); __st7735_write_byte(&self->base, 0x08); __st7735_write_byte(&self->base, 0x1E);
    __st7735_write_byte(&self->base, 0x22); __st7735_write_byte(&self->base, 0x1D); __st7735_write_byte(&self->base, 0x18); __st7735_write_byte(&self->base, 0x1E);
    __st7735_write_byte(&self->base, 0x1B); __st7735_write_byte(&self->base, 0x1A); __st7735_write_byte(&self->base, 0x24); __st7735_write_byte(&self->base, 0x2B);
    __st7735_write_byte(&self->base, 0x06); __st7735_write_byte(&self->base, 0x06); __st7735_write_byte(&self->base, 0x02); __st7735_write_byte(&self->base, 0x0F);
    __delay_ms(10);
    __st7735_write_cmd(&self->base, ST7735_CASET);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x02); __st7735_write_byte(&self->base, 0x08); __st7735_write_byte(&self->base, 0x81);
    __st7735_write_cmd(&self->base, ST7735_RASET);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x01); __st7735_write_byte(&self->base, 0x08); __st7735_write_byte(&self->base, 0xA0);
    __st7735_write_cmd(&self->base, ST7735_NORON);
    __delay_ms(10);
    __st7735_write_cmd(&self->base, ST7735_DISPON);
    __delay_ms(250);
    __delay_ms(250);
}

static void __st7735_init_cmd1(st7735_t *self) {
    __st7735_write_cmd(&self->base, ST7735_SWRESET);
    __delay_ms(150);
    __st7735_write_cmd(&self->base, ST7735_SLPOUT);
    __delay_ms(250);
    __delay_ms(250);
    __st7735_write_cmd(&self->base, ST7735_FRMCTR1);
    __st7735_write_byte(&self->base, 0x01);
    __st7735_write_byte(&self->base, 0x2C);
    __st7735_write_byte(&self->base, 0x2D);
    __st7735_write_cmd(&self->base, ST7735_FRMCTR2);
    __st7735_write_byte(&self->base, 0x01);
    __st7735_write_byte(&self->base, 0x2C);
    __st7735_write_byte(&self->base, 0x2D);
    __st7735_write_cmd(&self->base, ST7735_FRMCTR3);
    __st7735_write_byte(&self->base, 0x01); __st7735_write_byte(&self->base, 0x2C); __st7735_write_byte(&self->base, 0x2D);
    __st7735_write_byte(&self->base, 0x01); __st7735_write_byte(&self->base, 0x2C); __st7735_write_byte(&self->base, 0x2D);
    __st7735_write_cmd(&self->base, ST7735_INVCTR);
    __st7735_write_byte(&self->base, 0x07);
    __st7735_write_cmd(&self->base, ST7735_PWCTR1);
    __st7735_write_byte(&self->base, 0xA2);
    __st7735_write_byte(&self->base, 0x02);
    __st7735_write_byte(&self->base, 0x84);
    __st7735_write_cmd(&self->base, ST7735_PWCTR2);
    __st7735_write_byte(&self->base, 0xC5);
    __st7735_write_cmd(&self->base, ST7735_PWCTR3);
    __st7735_write_byte(&self->base, 0x0A);
    __st7735_write_byte(&self->base, 0x00);
    __st7735_write_cmd(&self->base, ST7735_PWCTR4);
    __st7735_write_byte(&self->base, 0x8A);
    __st7735_write_byte(&self->base, 0x2A);
    __st7735_write_cmd(&self->base, ST7735_PWCTR5);
    __st7735_write_byte(&self->base, 0x8A);
    __st7735_write_byte(&self->base, 0xEE);
    __st7735_write_cmd(&self->base, ST7735_VMCTR1);
    __st7735_write_byte(&self->base, 0x0E);
    __st7735_write_cmd(&self->base, ST7735_INVOFF);
    __st7735_write_cmd(&self->base, ST7735_MADCTL);
    __st7735_write_byte(&self->base, 0xC8);
    __st7735_write_cmd(&self->base, ST7735_COLMOD);
    __st7735_write_byte(&self->base, 0x05); 
}

static void __st7735_init_cmd2_green(st7735_t *self) {
    __st7735_write_cmd(&self->base, ST7735_CASET);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x02);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x7F + 0x02);
    __st7735_write_cmd(&self->base, ST7735_RASET);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x01);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x9F + 0x01);
}

static void __st7735_init_cmd2_red(st7735_t *self) {
    __st7735_write_cmd(&self->base, ST7735_CASET);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x00);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x7F);
    __st7735_write_cmd(&self->base, ST7735_RASET);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x00);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x9F);
}

static void __st7735_init_cmd3(st7735_t *self) {
    __st7735_write_cmd(&self->base, ST7735_GMCTRP1);
    __st7735_write_byte(&self->base, 0x02); __st7735_write_byte(&self->base, 0x1C); __st7735_write_byte(&self->base, 0x07); __st7735_write_byte(&self->base, 0x12);
    __st7735_write_byte(&self->base, 0x37); __st7735_write_byte(&self->base, 0x32); __st7735_write_byte(&self->base, 0x29); __st7735_write_byte(&self->base, 0x2D);
    __st7735_write_byte(&self->base, 0x29); __st7735_write_byte(&self->base, 0x25); __st7735_write_byte(&self->base, 0x2B); __st7735_write_byte(&self->base, 0x39);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x01); __st7735_write_byte(&self->base, 0x03); __st7735_write_byte(&self->base, 0x10);
    __st7735_write_cmd(&self->base, ST7735_GMCTRN1);
    __st7735_write_byte(&self->base, 0x03); __st7735_write_byte(&self->base, 0x1D); __st7735_write_byte(&self->base, 0x07); __st7735_write_byte(&self->base, 0x06);
    __st7735_write_byte(&self->base, 0x2E); __st7735_write_byte(&self->base, 0x2C); __st7735_write_byte(&self->base, 0x29); __st7735_write_byte(&self->base, 0x2D);
    __st7735_write_byte(&self->base, 0x2E); __st7735_write_byte(&self->base, 0x2E); __st7735_write_byte(&self->base, 0x37); __st7735_write_byte(&self->base, 0x3F);
    __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x00); __st7735_write_byte(&self->base, 0x02); __st7735_write_byte(&self->base, 0x10);
    __st7735_write_cmd(&self->base, ST7735_NORON);
    __delay_ms(10);
    __st7735_write_cmd(&self->base, ST7735_DISPON);
    __delay_ms(100);
}



// Function for Hardware Reset pin 
void st7735_reset(st7735_t *self) {
    self->rst->value.set(self->rst, 1);
    __delay_ms(10);
    self->rst->value.set(self->rst, 0);
    __delay_ms(10);
    self->rst->value.set(self->rst, 1);
    __delay_ms(10);
}


// Init Green PCB version 
static void __st7735_green_init(st7735_t *self){
#if defined TFT_ENABLE_RESET
    st7735_reset(self);
#endif
    self->dc->value.set(self->dc, 0);
    __st7735_init_cmd1(self);
    __st7735_init_cmd2_green(self);
    __st7735_init_cmd3(self);
    self->_colstart = 2;
    self->_rowstart = 1;
}

// Init Red PCB version 
static void __st7735_red_init(st7735_t *self) {
#if defined TFT_ENABLE_RESET
    st7735_reset(self);
#endif
    tft_dc_low();
    __st7735_init_cmd1(self);
    __st7735_init_cmd2_red(self);
    __st7735_init_cmd3(self);
}

// Init Black PCB version
static void __st7735_black_init(st7735_t *self) {
#if defined TFT_ENABLE_RESET
    st7735_reset(self);
#endif
    tft_dc_low();
    __st7735_init_cmd1(self);
    __st7735_init_cmd2_red(self);
    __st7735_init_cmd3(self);
    __st7735_write_cmd(&self->base, ST7735_MADCTL);
    __st7735_write_byte(&self->base, 0xC0);
}

// Generic PCB init function
static void __st7735_generic_init(st7735_t *self) {
    #if defined TFT_ENABLE_RESET
    st7735_reset(self);
    #endif
    tft_dc_low();
    __st7735_init_cmd_generic(self);
}


void __st7355_push_color(display_t *display, uint16_t color){
    st7735_t *self = display->impl;
    uint8_t hi_lo[2] = {
        color >> 8,
        color
    };

    self->dc->value.set(self->dc, 1);
    self->cs->value.set(self->cs, 0);
    self->base.io->write(self->base.io, hi_lo, 2);
    self->cs->value.set(self->cs, 1);
}

static code_t __st7735_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    st7735_t *self = surface->impl;
    if ((x >= self->base.width) || (y >= self->base.height)) {
        return CODE_OUT_OF_BOUNDS;
    }
        
    __st7735_set_addr_win(self, x, y, x + 1, y + 1);
    __st7735_write_data(self, (&color) + 1, 1);
    __st7735_write_data(self, &color, 1);
}

static code_t __st7735_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    st7735_t *self = surface->impl;
    uint8_t hi, lo;
    
    // TODO: account for scrolling here? if drawing off-canvas?
    if (w < 1 || h < 1) {
        return CODE_INVALID_SIZE;
    }

    if ((x >= self->base.width) || (y >= self->base.height))
        return;
    if ((x + (w - 1)) >= self->base.width)  
        w = self->base.width  - x;
    if ((y + (h - 1)) >= self->base.height) 
        h = self->base.height - y;

    __st7735_set_addr_win(self, x, y, w - 1, h - 1);
    
    // hi = color.color16 >> 8; 
    // lo = color.color16;
    self->dc->value.set(self->dc, 1);
    self->cs->value.set(self->cs, 0);

    for (y = h; y > 0; y--) {
        for (x = w; x > 0; x--) {
            __st7735_write_data(&self->base, (&color) + 1, 1);
            __st7735_write_data(&self->base, &color, 1);
            // self->base.io->write_byte(&self->base.io, &hi); 
            // self->base.io->write_byte(&self->base.io, &lo);
        }
    }
    self->cs->value.set(self->cs, 1);
}

code_t st7735_init(st7735_t *self, st7735_pcb_type_t pcb_type, display_dim_t width, display_dim_t height, stream_t *io, io_pin_t *dc, io_pin_t *cs, io_pin_t *rst) {
    self->base.impl = self;
    self->pcb_type = pcb_type;
    self->base.io = io;
    self->base.width = width;
    self->base.height = height;
    self->base.write_cmd = __st7735_write_cmd;
    self->base.write_data = __st7735_write_data;

    self->_colstart = 0;
    self->_rowstart = 0;
    self->_rotation = 0;
    self->_xstart = 0;
    self->_ystart = 0;

    if (self->pcb_type == ST7735_PCB_GREEN) {
        __st7735_green_init(self);
    } else if (self->pcb_type == ST7735_PCB_RED) {
        __st7735_red_init(self);
    } else if (self->pcb_type == ST7735_PCB_BLACK) {
        __st7735_black_init(self);
    } else if (self->pcb_type == ST7735_PCB_GENERIC) {
        __st7735_generic_init(self);
    } else {
        return CODE_ERROR;
    }

    display_init(&self->base, self, width, height, __st7735_draw_px, __st7735_fill_rect);
    
    return CODE_SUCCESS;
}



/*
  SPI displays set an address window rectangle for blitting pixels
  Parameter1:  x0 Top left corner x coordinate
  Parameter2:  y0 Top left corner y coordinate
  Parameter3:  x1 Lower right corner x coordinate
  Parameter4:  y1 Lower right corner y coordinate
 https://en.wikipedia.org/wiki/Bit_blit
*/
void __st7735_set_addr_win(st7735_t *self, uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1){
  __st7735_write_cmd(&self->base, ST7735_CASET);
  __st7735_write_byte(&self->base, 0);
  __st7735_write_byte(&self->base, x0 + self->_xstart);
  __st7735_write_byte(&self->base, 0);
  __st7735_write_byte(&self->base, x1 + self->_xstart);
  __st7735_write_cmd(&self->base, ST7735_RASET);
  __st7735_write_byte(&self->base, 0);
  __st7735_write_byte(&self->base, y0 + self->_ystart);
  __st7735_write_byte(&self->base, 0);
  __st7735_write_byte(&self->base, y1 + self->_ystart);
  __st7735_write_cmd(&self->base, ST7735_RAMWR); // Write to RAM
}

void invertDisplay(st7735_t *self, bool invert) {
  if (invert)
    __st7735_write_cmd(&self->base, ST7735_INVON);
  else
    __st7735_write_cmd(&self->base, ST7735_INVOFF);
}

#ifdef TFT_ENABLE_SCROLL
void __st7735_set_scroll_def(st7735_t *self, uint8_t top_fix_height, uint8_t bottom_fix_height, bool _scroll_direction){
  uint8_t scroll_height;
  scroll_height = self->base.height - top_fix_height - bottom_fix_height;
  __st7735_write_cmd(&self->base, ST7735_VSCRDEF);
  __st7735_write_byte(&self->base, 0x00);
  __st7735_write_byte(&self->base, top_fix_height);
  __st7735_write_byte(&self->base, 0x00);
  __st7735_write_byte(&self->base, scroll_height);
  __st7735_write_byte(&self->base, 0x00);
  __st7735_write_byte(&self->base, bottom_fix_height);
  __st7735_write_cmd(&self->base, ST7735_MADCTL);
  if(_scroll_direction){
    if(self->pcb_type == 0){
      __st7735_write_byte(&self->base, 0xD8);
    }
    if(self->pcb_type == 1){
      __st7735_write_byte(&self->base, 0xD0);
    }
    if(self->pcb_type == 2){
      __st7735_write_byte(&self->base, 0x18);
    }
  }
  else{
    if(self->pcb_type == 0){
      __st7735_write_byte(&self->base, 0xC8);
    }
    if(self->pcb_type == 1){
      __st7735_write_byte(&self->base, 0xC0);
    }
    if(self->pcb_type == 2){
      __st7735_write_byte(&self->base, 0x08);
    }
  }
}

void __st7735_vertical_scroll(st7735_t *self, uint8_t _vsp) {
    __st7735_write_cmd(&self->base, ST7735_VSCRSADD);
    __st7735_write_byte(&self->base, 0x00);
    __st7735_write_byte(&self->base, _vsp);
}
#endif

void __st7355_normal_display(st7735_t *self) {
    __st7735_write_cmd(&self->base, ST7735_NORON);
}

static void __st7735_set_rotation(display_t *display, display_rotation_t m) {
    st7735_t *self = display->impl;
    // m can be 0-3
    uint8_t madctl = 0;

    self->_rotation = m % 4;

    switch (self->_rotation) {
    case 0:
        madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MY | ST7735_MADCTL_RGB;
        self->_xstart = self->_colstart;
        self->_ystart = self->_rowstart;
        break;
    case 1:
        madctl = ST7735_MADCTL_MY | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
        self->_ystart = self->_colstart;
        self->_xstart = self->_rowstart;
        break;
    case 2:
        madctl = ST7735_MADCTL_RGB;
        self->_xstart = self->_colstart;
        self->_ystart = self->_rowstart;
        break;
    case 3:
        madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
        self->_ystart = self->_colstart;
        self->_xstart = self->_rowstart;
        break;
    }
    __st7735_write_cmd(&self->base, ST7735_MADCTL);
    __st7735_write_byte(&self->base, madctl);
}
