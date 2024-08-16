// https://github.com/bablokb/pic-st7735
// https://www.waveshare.com/wiki/0.96inch_LCD_Module


#include <stdint.h>
#include <stdlib.h>
#include "t3/ic/displays/st7735.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "t3/io/board.h"

#if defined(TFT_ENABLE_TEXT) && ! defined(TFT_ENABLE_FONTS)
#include "t3/gui/fonts.h"
#endif


// for compatabilitiy with display interface
static code_t __st7735_display_write_cmd(display_t *display, void *cmd, len_t len) {
    st7735_t *self = (st7735_t *)display->impl;
    self->dc->value.set(self->dc, 0);
    self->cs->value.set(self->cs, 0);
    sleep_us(1);
    code_t result = display->io->write(display->io, cmd, len);
    sleep_us(1);
    self->cs->value.set(self->cs, 1);  
    return result;
}

static code_t __st7735_write_cmd(st7735_t *self, byte_t cmd) {
    return __st7735_display_write_cmd(&self->base, &cmd, 1);
    // self->dc->value.set(self->dc, 0);
    // self->cs->value.set(self->cs, 0);
    // sleep_us(1);
    // self->base.io->write_byte(self->base.io, &cmd);
    // sleep_us(1);
    // self->cs->value.set(self->cs, 1);  
}

// for compatabilitiy with display interface
static code_t __st7735_display_write_data(display_t *display, void *data, len_t len) {
    st7735_t *self = (st7735_t *)display->impl;
    self->dc->value.set(self->dc, 1);
    self->cs->value.set(self->cs, 0);
    sleep_us(1);
    code_t result = display->io->write(display->io, data, len); 
    sleep_us(1);
    self->cs->value.set(self->cs, 1);
    return result;
}

// Write SPI data
static code_t __st7735_write_data(st7735_t *self, void *data, len_t len) {
    return __st7735_display_write_data(&self->base, data, len);
}

static code_t __st7735_write_byte(st7735_t *self, byte_t data) {
    return __st7735_write_data(self, &data, 1);
}

void __st7735_init_az(st7735_t *self) {
    st7735_reset(self);

	//************* Start Initial Sequence **********// 
	__st7735_write_cmd(self, 0x11);//Sleep exit 
	sleep_ms(120);
	__st7735_write_cmd(self, 0x21); 
	__st7735_write_cmd(self, 0x21); 

    // frame rate control
	__st7735_write_cmd(self, 0xB1); 
	__st7735_write_byte(self, 0x05);
	__st7735_write_byte(self, 0x3A);
	__st7735_write_byte(self, 0x3A);

    // frame rate control
	__st7735_write_cmd(self, 0xB2);
	__st7735_write_byte(self, 0x05);
	__st7735_write_byte(self, 0x3A);
	__st7735_write_byte(self, 0x3A);

    // frame rate control
	__st7735_write_cmd(self, 0xB3); 
	__st7735_write_byte(self, 0x05);  
	__st7735_write_byte(self, 0x3A);
	__st7735_write_byte(self, 0x3A);
	__st7735_write_byte(self, 0x05);
	__st7735_write_byte(self, 0x3A);
	__st7735_write_byte(self, 0x3A);

    // display inversion control
	__st7735_write_cmd(self, 0xB4);
	__st7735_write_byte(self, 0x03);

    // power control 1
	__st7735_write_cmd(self, 0xC0);
	__st7735_write_byte(self, 0x62);
	__st7735_write_byte(self, 0x02);
	__st7735_write_byte(self, 0x04);

    // power control 2
	__st7735_write_cmd(self, 0xC1);
	__st7735_write_byte(self, 0xC0);

    // power control 3
	__st7735_write_cmd(self, 0xC2);
	__st7735_write_byte(self, 0x0D);
	__st7735_write_byte(self, 0x00);

    // power control 4
	__st7735_write_cmd(self, 0xC3);
	__st7735_write_byte(self, 0x8D);
	__st7735_write_byte(self, 0x6A);   

    // power control 5
	__st7735_write_cmd(self, 0xC4);
	__st7735_write_byte(self, 0x8D); 
	__st7735_write_byte(self, 0xEE); 

    // VCOM control 1
	__st7735_write_cmd(self, 0xC5);  /*VCOM*/
	__st7735_write_byte(self, 0x0E); // -0.775

    // Gamma (‘+’polarity) Correction Characteristics Setting
	__st7735_write_cmd(self, 0xE0);
	__st7735_write_byte(self, 0x10);
	__st7735_write_byte(self, 0x0E);
	__st7735_write_byte(self, 0x02);
	__st7735_write_byte(self, 0x03);
	__st7735_write_byte(self, 0x0E);
	__st7735_write_byte(self, 0x07);
	__st7735_write_byte(self, 0x02);
	__st7735_write_byte(self, 0x07);
	__st7735_write_byte(self, 0x0A);
	__st7735_write_byte(self, 0x12);
	__st7735_write_byte(self, 0x27);
	__st7735_write_byte(self, 0x37);
	__st7735_write_byte(self, 0x00);
	__st7735_write_byte(self, 0x0D);
	__st7735_write_byte(self, 0x0E);
	__st7735_write_byte(self, 0x10);

    // Gamma (‘-’polarity) Correction Characteristics Setting
	__st7735_write_cmd(self, 0xE1);
	__st7735_write_byte(self, 0x10);
	__st7735_write_byte(self, 0x0E);
	__st7735_write_byte(self, 0x03);
	__st7735_write_byte(self, 0x03);
	__st7735_write_byte(self, 0x0F);
	__st7735_write_byte(self, 0x06);
	__st7735_write_byte(self, 0x02);
	__st7735_write_byte(self, 0x08);
	__st7735_write_byte(self, 0x0A);
	__st7735_write_byte(self, 0x13);
	__st7735_write_byte(self, 0x26);
	__st7735_write_byte(self, 0x36);
	__st7735_write_byte(self, 0x00);
	__st7735_write_byte(self, 0x0D);
	__st7735_write_byte(self, 0x0E);
	__st7735_write_byte(self, 0x10);

    // interface pixel format
	__st7735_write_cmd(self, 0x3A); 
	__st7735_write_byte(self, 0x05); // rgb565

    // Memory Data Access Control
	__st7735_write_cmd(self, 0x36);
    // 7  6  5  4  3   2  1  0
    // MY MX MV ML RGB MH -- --
    // MY: row address order
    // MX: column address order
    // MV: row/column exchange
    // ML: vertical refresh order | 0=top to bottom | 1=bottom to top
    // RGB: color order | 0=RGB | 1=BGR
    // MH: horizontal refresh order | 0=left to right | 1=right to left
    __st7735_write_byte(self, st7735_madctl_to_reg(self->madctl));
	// __st7735_write_byte(self, 0xA8);

    // display function control
    // __st7735_write_cmd(self, 0xB1);
	// __st7735_write_byte(self, 0xA8);

    // display on
	__st7735_write_cmd(self, 0x29);
}

static void __st7735_init_cmd_generic(st7735_t *self) {
    st7735_reset(self);

    __st7735_write_cmd(self, ST7735_SWRESET);
    sleep_ms(50);
    __st7735_write_cmd(self, ST7735_SLPOUT);
    sleep_ms(250);
    sleep_ms(250);
    __st7735_write_cmd(self, ST7735_COLMOD);
    __st7735_write_byte(self, 0x05);
    sleep_ms(10);
    __st7735_write_cmd(self, ST7735_FRMCTR1);
    __st7735_write_byte(self, 0x00);
    __st7735_write_byte(self, 0x06);
    __st7735_write_byte(self, 0x03);
    sleep_ms(10);
    __st7735_write_cmd(self, ST7735_MADCTL);
    __st7735_write_byte(self, 0x08);
    __st7735_write_cmd(self, ST7735_DISSET5);
    __st7735_write_byte(self, 0x15);
    __st7735_write_byte(self, 0x02);
    __st7735_write_cmd(self, ST7735_INVCTR);
    __st7735_write_byte(self, 0x00);
    __st7735_write_cmd(self, ST7735_PWCTR1);
    __st7735_write_byte(self, 0x02);
    __st7735_write_byte(self, 0x70);
    sleep_ms(10);
    __st7735_write_cmd(self, ST7735_PWCTR2);
    __st7735_write_byte(self, 0x05);
    __st7735_write_cmd(self, ST7735_PWCTR3);
    __st7735_write_byte(self, 0x01);
    __st7735_write_byte(self, 0x02);
    __st7735_write_cmd(self, ST7735_VMCTR1);
    __st7735_write_byte(self, 0x3C);
    __st7735_write_byte(self, 0x38);
    sleep_ms(10);
    __st7735_write_cmd(self, ST7735_PWCTR6);
    __st7735_write_byte(self, 0x11);
    __st7735_write_byte(self, 0x15);
    __st7735_write_cmd(self, ST7735_GMCTRP1);
    __st7735_write_byte(self, 0x09); __st7735_write_byte(self, 0x16); __st7735_write_byte(self, 0x09); __st7735_write_byte(self, 0x20);
    __st7735_write_byte(self, 0x21); __st7735_write_byte(self, 0x1B); __st7735_write_byte(self, 0x13); __st7735_write_byte(self, 0x19);
    __st7735_write_byte(self, 0x17); __st7735_write_byte(self, 0x15); __st7735_write_byte(self, 0x1E); __st7735_write_byte(self, 0x2B);
    __st7735_write_byte(self, 0x04); __st7735_write_byte(self, 0x05); __st7735_write_byte(self, 0x02); __st7735_write_byte(self, 0x0E);
    __st7735_write_cmd(self, ST7735_GMCTRN1);
    __st7735_write_byte(self, 0x0B); __st7735_write_byte(self, 0x14); __st7735_write_byte(self, 0x08); __st7735_write_byte(self, 0x1E);
    __st7735_write_byte(self, 0x22); __st7735_write_byte(self, 0x1D); __st7735_write_byte(self, 0x18); __st7735_write_byte(self, 0x1E);
    __st7735_write_byte(self, 0x1B); __st7735_write_byte(self, 0x1A); __st7735_write_byte(self, 0x24); __st7735_write_byte(self, 0x2B);
    __st7735_write_byte(self, 0x06); __st7735_write_byte(self, 0x06); __st7735_write_byte(self, 0x02); __st7735_write_byte(self, 0x0F);
    sleep_ms(10);
    __st7735_write_cmd(self, ST7735_CASET);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x02); __st7735_write_byte(self, 0x08); __st7735_write_byte(self, 0x81);
    __st7735_write_cmd(self, ST7735_RASET);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x01); __st7735_write_byte(self, 0x08); __st7735_write_byte(self, 0xA0);
    __st7735_write_cmd(self, ST7735_NORON);
    sleep_ms(10);
    __st7735_write_cmd(self, ST7735_DISPON);
    sleep_ms(250);
    sleep_ms(250);
}

static void __st7735_init_cmd1(st7735_t *self) {
    __st7735_write_cmd(self, ST7735_SWRESET);
    sleep_ms(150);
    __st7735_write_cmd(self, ST7735_SLPOUT);
    sleep_ms(250);
    sleep_ms(250);
    __st7735_write_cmd(self, ST7735_FRMCTR1);
    __st7735_write_byte(self, 0x01);
    __st7735_write_byte(self, 0x2C);
    __st7735_write_byte(self, 0x2D);
    __st7735_write_cmd(self, ST7735_FRMCTR2);
    __st7735_write_byte(self, 0x01);
    __st7735_write_byte(self, 0x2C);
    __st7735_write_byte(self, 0x2D);
    __st7735_write_cmd(self, ST7735_FRMCTR3);
    __st7735_write_byte(self, 0x01); __st7735_write_byte(self, 0x2C); __st7735_write_byte(self, 0x2D);
    __st7735_write_byte(self, 0x01); __st7735_write_byte(self, 0x2C); __st7735_write_byte(self, 0x2D);
    __st7735_write_cmd(self, ST7735_INVCTR);
    __st7735_write_byte(self, 0x07);
    __st7735_write_cmd(self, ST7735_PWCTR1);
    __st7735_write_byte(self, 0xA2);
    __st7735_write_byte(self, 0x02);
    __st7735_write_byte(self, 0x84);
    __st7735_write_cmd(self, ST7735_PWCTR2);
    __st7735_write_byte(self, 0xC5);
    __st7735_write_cmd(self, ST7735_PWCTR3);
    __st7735_write_byte(self, 0x0A);
    __st7735_write_byte(self, 0x00);
    __st7735_write_cmd(self, ST7735_PWCTR4);
    __st7735_write_byte(self, 0x8A);
    __st7735_write_byte(self, 0x2A);
    __st7735_write_cmd(self, ST7735_PWCTR5);
    __st7735_write_byte(self, 0x8A);
    __st7735_write_byte(self, 0xEE);
    __st7735_write_cmd(self, ST7735_VMCTR1);
    __st7735_write_byte(self, 0x0E);
    __st7735_write_cmd(self, ST7735_INVOFF);
    __st7735_write_cmd(self, ST7735_MADCTL);
    __st7735_write_byte(self, 0xC8);
    __st7735_write_cmd(self, ST7735_COLMOD);
    __st7735_write_byte(self, 0x05); 
}

static void __st7735_init_cmd2_green(st7735_t *self) {
    __st7735_write_cmd(self, ST7735_CASET);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x02);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x7F + 0x02);
    __st7735_write_cmd(self, ST7735_RASET);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x01);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x9F + 0x01);
}

static void __st7735_init_cmd2_red(st7735_t *self) {
    __st7735_write_cmd(self, ST7735_CASET);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x00);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x7F);
    __st7735_write_cmd(self, ST7735_RASET);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x00);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x9F);
}

static void __st7735_init_cmd3(st7735_t *self) {
    __st7735_write_cmd(self, ST7735_GMCTRP1);
    __st7735_write_byte(self, 0x02); __st7735_write_byte(self, 0x1C); __st7735_write_byte(self, 0x07); __st7735_write_byte(self, 0x12);
    __st7735_write_byte(self, 0x37); __st7735_write_byte(self, 0x32); __st7735_write_byte(self, 0x29); __st7735_write_byte(self, 0x2D);
    __st7735_write_byte(self, 0x29); __st7735_write_byte(self, 0x25); __st7735_write_byte(self, 0x2B); __st7735_write_byte(self, 0x39);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x01); __st7735_write_byte(self, 0x03); __st7735_write_byte(self, 0x10);
    __st7735_write_cmd(self, ST7735_GMCTRN1);
    __st7735_write_byte(self, 0x03); __st7735_write_byte(self, 0x1D); __st7735_write_byte(self, 0x07); __st7735_write_byte(self, 0x06);
    __st7735_write_byte(self, 0x2E); __st7735_write_byte(self, 0x2C); __st7735_write_byte(self, 0x29); __st7735_write_byte(self, 0x2D);
    __st7735_write_byte(self, 0x2E); __st7735_write_byte(self, 0x2E); __st7735_write_byte(self, 0x37); __st7735_write_byte(self, 0x3F);
    __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x00); __st7735_write_byte(self, 0x02); __st7735_write_byte(self, 0x10);
    __st7735_write_cmd(self, ST7735_NORON);
    sleep_ms(10);
    __st7735_write_cmd(self, ST7735_DISPON);
    sleep_ms(100);
}

/*******************************************************************************
function:
	Setting backlight
parameter	:
	  value : Range 0~1000   Duty cycle is value/1000	
*******************************************************************************/
void st7735_set_backlight(st7735_t *self, uint16_t value) {
    // TODO: pwm controlled
	// DEV_Set_PWM(Value);
}

/*
  SPI displays set an address window rectangle for blitting pixels
  Parameter1:  x0 Top left corner x coordinate
  Parameter2:  y0 Top left corner y coordinate
  Parameter3:  x1 Lower right corner x coordinate
  Parameter4:  y1 Lower right corner y coordinate
 https://en.wikipedia.org/wiki/Bit_blit
*/
void ___st7735_set_addr_win(st7735_t *self, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    // this driver natively supports resolutions up to 132x162
    // not all displays are this size, so offset indicates the difference
    // between the display size and driver size so that the screen
    // is always centered.

    
    uint16_t xs = x0 + self->win_offset.x;
    uint16_t xe = x1 + self->win_offset.x;
    uint16_t ys = y0 + self->win_offset.y;
    uint16_t ye = y1 + self->win_offset.y;

    // for some reason these commands take 16bit values even though the 
    // driver doesn't support dimensions over 8bit... so we shift the
    // first byte for good measure but is should effectively always be 0.

    // set col/x/horizontal range
    __st7735_write_cmd(self, ST7735_CASET);
    __st7735_write_byte(self, xs >> 8);
    __st7735_write_byte(self, xs & 0xff);
    __st7735_write_byte(self, xe >> 8);
    __st7735_write_byte(self, xe & 0xff);

    // set row/y/vertical range
    __st7735_write_cmd(self, ST7735_RASET);
    __st7735_write_byte(self, ys >> 8);
    __st7735_write_byte(self, ys & 0xff);
    __st7735_write_byte(self, ye >> 8);
    __st7735_write_byte(self, ye & 0xff);
    __st7735_write_cmd(self, ST7735_RAMWR); // Write to RAM
}

void __st7735_set_addr_win(st7735_t *self, uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
    __st7735_write_cmd(self, ST7735_CASET);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, x0 + self->_xstart);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, x1 + self->_xstart);
    __st7735_write_cmd(self, ST7735_RASET);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, y0 + self->_ystart);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, y1 + self->_ystart);
    __st7735_write_cmd(self, ST7735_RAMWR); // Write to RAM
}

// Function for Hardware Reset pin 
void st7735_reset(st7735_t *self) {
    validate(self->rst != NULL);

    self->rst->value.set(self->rst, 1);
    sleep_ms(200);
    self->rst->value.set(self->rst, 0);
    sleep_ms(200);
    self->rst->value.set(self->rst, 1);
    sleep_ms(200);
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
    self->dc->value.set(self->dc, 0);
    __st7735_init_cmd1(self);
    __st7735_init_cmd2_red(self);
    __st7735_init_cmd3(self);
}

// Init Black PCB version
static void __st7735_black_init(st7735_t *self) {
#if defined TFT_ENABLE_RESET
    st7735_reset(self);
#endif
    self->dc->value.set(self->dc, 0);
    __st7735_init_cmd1(self);
    __st7735_init_cmd2_red(self);
    __st7735_init_cmd3(self);
    __st7735_write_cmd(self, ST7735_MADCTL);
    __st7735_write_byte(self, 0xC0);
}

// Generic PCB init function
static void __st7735_generic_init(st7735_t *self) {
    #if defined TFT_ENABLE_RESET
    st7735_reset(self);
    #endif
    self->dc->value.set(self->dc, 0);
    __st7735_init_cmd_generic(self);
}

static void __st7735_data_mode(st7735_t *self) {
    self->dc->value.set(self->dc, 1);
}

static void __st7735_cmd_mode(st7735_t *self) {
    self->dc->value.set(self->dc, 0);
}

static void __st7735_select(st7735_t *self) {
    self->cs->value.set(self->cs, 0);
}

static void __st7735_deselect(st7735_t *self) {
    self->cs->value.set(self->cs, 1);
}

void __st7355_push_color(display_t *display, uint16_t color) {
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

    return CODE_SUCCESS;
}

static code_t __st7735_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    st7735_t *self = surface->impl;
    uint8_t hi, lo, i;
    static byte_t px_buf[4] = {0,0,0,0};
    
    // TODO: account for scrolling here? if drawing off-canvas?
    if (w < 1 || h < 1) {
        return CODE_INVALID_SIZE;
    }

    if ((x >= self->base.width) || (y >= self->base.height))
        return CODE_OUT_OF_BOUNDS;
    if ((x + (w - 1)) >= self->base.width)  
        w = self->base.width  - x;
    if ((y + (h - 1)) >= self->base.height) 
        h = self->base.height - y;

    __st7735_set_addr_win(self, x, y, w - 1, h - 1);
    
        len_t px_cnt;
    len_t bits_per_px;
    len_t buf_len = color_get_bytes(&color, surface->color_mode, &px_cnt, &bits_per_px, px_buf);

    // hi = color.color16 >> 8; 
    // lo = color.color16;
    self->dc->value.set(self->dc, 1);
    self->cs->value.set(self->cs, 0);

    if (px_cnt > 1) {
        // some color modes (RGB444) split pixels across bytes, so half of the px is in one bytes,
        // and the other half is in the next meaning we need to make sure we aren't writing too many
        // pxs when writing this type of px data.
        // ex. odd-numbered lengths, fill_rect 23x17 would end up filling 24x18 if we don't stop 
        // writing the px data halfway through it
        // TODO: 
    } else if (px_cnt == 1) {
        // color modes with 1 px per payload can simply write the number of times requested
        // by the drawing shape/area
        for (y = h; y > 0; y--) {
            for (x = w; x > 0; x--) {
                __st7735_write_data(self, px_buf, buf_len);
            }
        }
    } else {
        return error(CODE_ERROR, "failed to get color bytes for color %u in color_mode %u", color.color32, surface->color_mode);
    }

    
    self->cs->value.set(self->cs, 1);

    return CODE_SUCCESS;
}

static uint8_t st7735_madctl_to_reg(st7735_madctl_t madctl) {
    uint8_t reg = 0;
    reg |= madctl.row_addr_order << 7;
    reg |= madctl.col_addr_order << 6;
    reg |= madctl.row_col_exchange << 5;
    reg |= madctl.vscan_dir << 4;
    reg |= madctl.hscan_dir << 3;
    reg |= madctl.color_order << 2;
    return reg;
}

st7735_madctl_t st7735_madctl_from_reg(uint8_t reg) {
    return (st7735_madctl_t){
        .row_addr_order = (reg >> 7) & 0x1,
        .col_addr_order = (reg >> 6) & 0x1,
        .row_col_exchange = (reg >> 5) & 0x1,
        .vscan_dir = (reg >> 4) & 0x1,
        .hscan_dir = (reg >> 3) & 0x1,
        .color_order = (reg >> 2) & 0x1
    };
}

st7735_madctl_t st7735_madctl(st7735_mem_dir_t row_addr_order, st7735_mem_dir_t col_addr_order,  bool row_col_exchange,
    st7735_scan_dir_t vscan_dir, st7735_scan_dir_t hscan_dir, st7735_color_order_t color_order) {
    return (st7735_madctl_t){
        .row_addr_order = row_addr_order,
        .col_addr_order = col_addr_order,
        .row_col_exchange = row_col_exchange,
        .vscan_dir = vscan_dir,
        .hscan_dir = hscan_dir,
        .color_order = color_order
    };
}


code_t st7735_spi_init(spi_t *spi, pin_number_t sck_pin, pin_number_t sda_pin) {
    assert(spi->board != NULL);

    io_pin_t *sck = board_get_pin(spi->board, sck_pin);
    io_pin_t *sda = board_get_pin(spi->board, sda_pin);

    spi->config.baudrate = 1000000; // 1Mhz
    spi->config.phase = SPI_PHASE_0;
    spi->config.polarity = SPI_POLARITY_0;
    return spi_activate(spi, sck, sda, sda, NULL);
}

code_t st7735_init(st7735_t *self, st7735_pcb_type_t pcb_type, display_dim_t width,
    display_dim_t height, st7735_madctl_t madctl, stream_t *io, io_pin_t *dc, io_pin_t *cs, io_pin_t *rst) {
    validate(dc != NULL);
    validate(cs != NULL);

    self->base.impl = self;
    self->pcb_type = pcb_type;
    self->dc = dc;
    self->cs = cs;
    self->rst = rst;
    self->madctl = madctl;


    io_pin_set_function(self->cs->pin_num, IO_PIN_FUNC_GPIO);
    io_pin_set_pull(self->cs, IO_PULL_UP);
    cs->value.set(self->cs, 1);
    io_pin_set_function(self->dc->pin_num, IO_PIN_FUNC_GPIO);
    dc->value.set(self->dc, 0);
    if (rst != NULL) {
        io_pin_set_function(self->rst->pin_num, IO_PIN_FUNC_GPIO);
        io_pin_set_pull(self->rst, IO_PULL_UP);
        self->rst->value.set(self->rst, 0);
    }

    if (self->madctl.row_col_exchange) {
        self->win_offset = (pt2_t){
            .x = (ST7735_DRIVER_HEIGHT - width) / 2,
            .y = (ST7735_DRIVER_WIDTH - height) / 2
        };
    } else {
        self->win_offset = (pt2_t){
            .x = (ST7735_DRIVER_WIDTH - width) / 2,
            .y = (ST7735_DRIVER_HEIGHT - height) / 2
        };
    }

    self->_colstart = 0;
    self->_rowstart = 0;
    self->_rotation = 0;
    self->_xstart = self->win_offset.x;
    self->_ystart = self->win_offset.y;

    color_modes_t supported_color_modes = {
        .modes = (color_mode_t[]){
            COLOR_MODE_RGB111,
            COLOR_MODE_RGB444,
            COLOR_MODE_RGB565,
            COLOR_MODE_RGB666,
        },
        .len = 4
    };



    display_init(&self->base, self, width, height, supported_color_modes, COLOR_MODE_RGB565, __st7735_draw_px, __st7735_fill_rect);
    self->base.io = io;
    self->base.write_cmd = __st7735_display_write_cmd;
    self->base.write_data = __st7735_display_write_data;

    __st7735_init_az(self);

    // if (self->pcb_type == ST7735_PCB_GREEN) {
    //     __st7735_green_init(self);
    // } else if (self->pcb_type == ST7735_PCB_RED) {
    //     __st7735_red_init(self);
    // } else if (self->pcb_type == ST7735_PCB_BLACK) {
    //     __st7735_black_init(self);
    // } else if (self->pcb_type == ST7735_PCB_GENERIC) {
    //     __st7735_generic_init(self);
    // } else {
    //     return CODE_ERROR;
    // }

    
    return CODE_SUCCESS;
}




void __st7735_invert_display(st7735_t *self, bool invert) {
    if (invert) {
        __st7735_write_cmd(self, ST7735_INVON);
    } else {
        __st7735_write_cmd(self, ST7735_INVOFF);
    }
}

#ifdef TFT_ENABLE_SCROLL
void __st7735_set_scroll_def(st7735_t *self, uint8_t top_fix_height, uint8_t bottom_fix_height, bool _scroll_direction) {
    uint8_t scroll_height;
    scroll_height = self->base.height - top_fix_height - bottom_fix_height;
    __st7735_write_cmd(self, ST7735_VSCRDEF);
    __st7735_write_byte(self, 0x00);
    __st7735_write_byte(self, top_fix_height);
    __st7735_write_byte(self, 0x00);
    __st7735_write_byte(self, scroll_height);
    __st7735_write_byte(self, 0x00);
    __st7735_write_byte(self, bottom_fix_height);
    __st7735_write_cmd(self, ST7735_MADCTL);
    if (_scroll_direction) {
        if(self->pcb_type == 0){
            __st7735_write_byte(self, 0xD8);
        }
        if(self->pcb_type == 1){
            __st7735_write_byte(self, 0xD0);
        }
        if(self->pcb_type == 2){
            __st7735_write_byte(self, 0x18);
        }
    } else {
        if (self->pcb_type == 0){
            __st7735_write_byte(self, 0xC8);
        }
        if (self->pcb_type == 1){
            __st7735_write_byte(self, 0xC0);
        }
        if (self->pcb_type == 2){
            __st7735_write_byte(self, 0x08);
        }
    }
}

void __st7735_vertical_scroll(st7735_t *self, uint8_t _vsp) {
    __st7735_write_cmd(self, ST7735_VSCRSADD);
    __st7735_write_byte(self, 0x00);
    __st7735_write_byte(self, _vsp);
}
#endif

void __st7355_normal_display(st7735_t *self) {
    __st7735_write_cmd(self, ST7735_NORON);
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
    __st7735_write_cmd(self, ST7735_MADCTL);
    __st7735_write_byte(self, madctl);
}
