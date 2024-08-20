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


static code_t __st7735_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color);
static code_t __st7735_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
static code_t __st7735_display_write_cmd(display_t *display, void *cmd, len_t len);
static code_t __st7735_write_cmd(st7735_t *self, byte_t cmd);
static code_t __st7735_display_write_data(display_t *display, void *data, len_t len);
static code_t __st7735_display_write_data(display_t *display, void *data, len_t len);
static code_t __st7735_write_data(st7735_t *self, void *data, len_t len);
static code_t __st7735_write_byte(st7735_t *self, byte_t data);
static code_t __st7735_display_set_backlight(display_t *display, float value);
static code_t __st7735_display_set_rotation(display_t *display, display_rotation_t r);
static void __st7735_set_rotation(st7735_t *self, display_rotation_t r, bool send_cmd);


static void __st7735_init_hw(st7735_t *self) {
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
    __st7735_write_byte(self, st7735_madctl_to_reg(self->base.madctl));
	// __st7735_write_byte(self, 0xA8);

    // display function control
    // __st7735_write_cmd(self, 0xB1);
	// __st7735_write_byte(self, 0xA8);

    // display on
	__st7735_write_cmd(self, 0x29);
}

/*
  SPI displays set an address window rectangle for blitting pixels
  Parameter1:  x0 Top left corner x coordinate
  Parameter2:  y0 Top left corner y coordinate
  Parameter3:  x1 Lower right corner x coordinate
  Parameter4:  y1 Lower right corner y coordinate
 https://en.wikipedia.org/wiki/Bit_blit
*/
static code_t __st7735_display_set_addr_win(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h) {
// void __st7735_set_addr_win(st7735_t *self, uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
    // this driver natively supports resolutions up to 132x162
    // not all displays are this size, so offset indicates the difference
    // between the display size and driver size so that the screen
    // is always centered.

    // also, for some reason these commands take 16bit values even though the 
    // driver doesn't support dimensions over 8bit... so we could shift the
    // first byte >> 8 for good measure but, is should effectively always be 0.

    st7735_t *self = display->impl;

    __st7735_write_cmd(self, ST7735_CASET);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, x0 + self->base.win.xstart);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, (x0 + (w - 1)) + self->base.win.xstart);
    __st7735_write_cmd(self, ST7735_RASET);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, y0 + self->base.win.ystart);
    __st7735_write_byte(self, 0);
    __st7735_write_byte(self, (y0 + (h - 1)) + self->base.win.ystart);
    __st7735_write_cmd(self, ST7735_RAMWR); // Write to RAM
}

code_t st7735_init(st7735_t *self, st7735_pcb_type_t pcb_type, display_dim_t width,
    display_dim_t height, display_rotation_t r, spi_t *spi, io_pin_t *dc, 
    io_pin_t *rst, io_pin_t *blk) {
    validate(spi != NULL);
    validate(dc != NULL);

    self->base.impl = self;
    self->pcb_type = pcb_type;
    self->dc = dc;
    self->spi = spi;
    self->rst = rst;

    spi->config.baudrate = 1000000; // 1Mhz
    spi->config.phase = SPI_PHASE_0;
    spi->config.polarity = SPI_POLARITY_0;
    spi_configure(spi);
    
    // io_pin_set_function(self->cs->pin_num, IO_PIN_FUNC_GPIO);
    // io_pin_set_pull(self->cs, IO_PULL_UP);
    // cs->value.set(self->cs, 1);
    io_pin_set_function(self->dc->pin_num, IO_PIN_FUNC_GPIO);
    dc->value.set(self->dc, 0);
    if (rst != NULL) {
        io_pin_set_function(self->rst->pin_num, IO_PIN_FUNC_GPIO);
        io_pin_set_pull(self->rst, IO_PULL_UP);
        self->rst->value.set(self->rst, 0);
    }

    if (blk != NULL) {
        pwmout_result_t result;
        pwmout_t *pwm = pwmout_create(blk, 1000, 100000, false, &result);
        if (result == PWMOUT_OK) {
            self->backlight_pwm = pwm;

            st7735_set_backlight(self, 1.0);
        } else {
            self->backlight_pwm = NULL;
            error(CODE_ERROR, "failed to create pwmout for backlight, pwmout_result: %i", result);
        }
    } else {
        self->backlight_pwm = NULL;
    }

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
    self->base.io = &spi->stream;

    self->base.madctl.rgb = true; // RGB format
    self->base.madctl.ml = false; // vsync top to bottom
    self->base.madctl.mh = false; // hsync left to right

    // set interface functions
    self->base.write_cmd = __st7735_display_write_cmd;
    self->base.write_data = __st7735_display_write_data;
    self->base.set_addr_win = __st7735_display_set_addr_win;
    self->base.can_set_backlight = display_caps_true;
    self->base.can_rotate = display_caps_true;
    self->base.can_scroll = display_caps_true;
    self->base.set_backlight = __st7735_display_set_backlight;
    self->base.set_rotation = __st7735_display_set_rotation;

    __st7735_set_rotation(self, r, false);
    __st7735_init_hw(self);

    return CODE_SUCCESS;
}

code_t st7735_spi_init(st7735_t *self, spi_t *spi, pin_number_t sck_pin, pin_number_t sda_pin, pin_number_t cs_pin) {
    assert(spi->board != NULL);

    io_pin_t *sck = board_get_pin(spi->board, sck_pin);
    io_pin_t *sda = board_get_pin(spi->board, sda_pin);
    io_pin_t *cs = board_get_pin(spi->board, cs_pin);


    spi->config.baudrate = 1000000; // 1Mhz
    spi->config.phase = SPI_PHASE_0;
    spi->config.polarity = SPI_POLARITY_0;
    return spi_activate(spi, sck, sda, NULL, cs);
}



// Function for Hardware Reset pin 
code_t st7735_reset(st7735_t *self) {
    validate(self->rst != NULL);

    self->rst->value.set(self->rst, 1);
    sleep_ms(200);
    self->rst->value.set(self->rst, 0);
    sleep_ms(200);
    self->rst->value.set(self->rst, 1);
    sleep_ms(200);

    return CODE_SUCCESS;
}

static void __st7735_data_mode(st7735_t *self) {
    self->dc->value.set(self->dc, 1);
}

static void __st7735_cmd_mode(st7735_t *self) {
    self->dc->value.set(self->dc, 0);
}

static void __st7735_select(st7735_t *self) {
    io_pin_set_active(self->spi->cs, true);
}

static void __st7735_deselect(st7735_t *self) {
    io_pin_set_active(self->spi->cs, false);
}

void __st7355_push_color(display_t *display, uint16_t color) {
    st7735_t *self = display->impl;
    uint8_t hi_lo[2] = {
        color >> 8,
        color
    };

    __st7735_data_mode(self);
    __st7735_select(self);
    self->base.io->write(self->base.io, hi_lo, 2);
    __st7735_deselect(self);
}

static byte_t __px_buf[4] = {0,0,0,0};
static len_t __buf_len;
static len_t __px_cnt;
static len_t __bits_per_px;

static code_t __st7735_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    st7735_t *self = surface->impl;
    if (x >= rect_width(&surface->rect) || y >= rect_height(&surface->rect)) {
        return CODE_OUT_OF_BOUNDS;
    }


    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
        
    __st7735_display_set_addr_win(&self->base, x, y, 1, 1);
    __st7735_write_data(self, __px_buf, __buf_len);
    // __st7735_write_data(self, (&color) + 1, 1);
    // __st7735_write_data(self, &color, 1);

    return CODE_SUCCESS;
}

static code_t __st7735_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    st7735_t *self = surface->impl;
    uint8_t hi, lo, i;
    
    // TODO: account for scrolling here? if drawing off-canvas?
    if (w < 1 || h < 1) {
        return CODE_INVALID_SIZE;
    }

    if ((x >= rect_width(&surface->rect)) || (y >= rect_height(&surface->rect)))
        return CODE_OUT_OF_BOUNDS;
    if ((x + (w - 1)) >= rect_width(&surface->rect))  
        w = rect_width(&surface->rect) - x;
    if ((y + (h - 1)) >= rect_height(&surface->rect)) 
        h = rect_height(&surface->rect) - y;

    __st7735_display_set_addr_win(&self->base, x, y, w, h);
    
    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);

    // hi = color.color16 >> 8; 
    // lo = color.color16;
    __st7735_data_mode(self);
    __st7735_select(self);

    if (__px_cnt > 1) {
        // some color modes (RGB444) split pixels across bytes, so half of the px is in one bytes,
        // and the other half is in the next meaning we need to make sure we aren't writing too many
        // pxs when writing this type of px data.
        // ex. odd-numbered lengths, fill_rect 23x17 would end up filling 24x18 if we don't stop 
        // writing the px data halfway through it
        // TODO: 
    } else if (__px_cnt == 1) {
        // color modes with 1 px per payload can simply write the number of times requested
        // by the drawing shape/area
        for (y = h; y > 0; y--) {
            for (x = w; x > 0; x--) {
                __st7735_write_data(self, __px_buf, __buf_len);
            }
        }
    } else {
        return error(CODE_ERROR, "failed to get color bytes for color %u in color_mode %u", color.color32, surface->color_mode);
    }

    
    __st7735_deselect(self);

    return CODE_SUCCESS;
}

// static void __st7735_display_draw_frame(display_t *display, frame_buf_t *frame) {
//     st7735_t *self = display->impl;
//     __st7735_set_addr_win(self, 0, 0, rect_width(&display->surface.rect) - 1, 
//         rect_height(&display->surface.rect) - 1);

//     __st7735_data_mode(self);
//     __st7735_select(self);
        
//     __st7735_write_data(self, frame->writer.data->buf, frame->writer.data->size);
// }


static uint8_t st7735_madctl_to_reg(display_madctl_t madctl) {
    uint8_t reg = 0;
    reg |= madctl.my << 7;
    reg |= madctl.mx << 6;
    reg |= madctl.mv << 5;
    reg |= madctl.ml << 4;
    reg |= madctl.rgb << 3;
    reg |= madctl.mh << 2;
    return reg;
}

display_madctl_t st7735_madctl_from_reg(uint8_t reg) {
    return (display_madctl_t){
        .my = (reg >> 7) & 0x1,
        .mx = (reg >> 6) & 0x1,
        .mv = (reg >> 5) & 0x1,
        .ml = (reg >> 4) & 0x1,
        .rgb = (reg >> 3) & 0x1,
        .mh = (reg >> 2) & 0x1,
    };
}


// for compatabilitiy with display interface
static code_t __st7735_display_write_cmd(display_t *display, void *cmd, len_t len) {
    st7735_t *self = (st7735_t *)display->impl;
    __st7735_cmd_mode(self);
    code_t result = CODE_SUCCESS;

    if (cmd != NULL && len > 0) {
        __st7735_select(self);
        // sleep_us(1);
        result = display->io->write(display->io, cmd, len);
        // sleep_us(1);
        __st7735_deselect(self);  
    }
    return result;
}

static code_t __st7735_write_cmd(st7735_t *self, byte_t cmd) {
    return __st7735_display_write_cmd(&self->base, &cmd, 1);
}

// for compatabilitiy with display interface
static code_t __st7735_display_write_data(display_t *display, void *data, len_t len) {
    st7735_t *self = (st7735_t *)display->impl;
    __st7735_data_mode(self);
    code_t result = CODE_SUCCESS;

    if (data != NULL && len > 0) {
        __st7735_select(self);
        // sleep_us(1);
        result = display->io->write(display->io, data, len); 
        // sleep_us(1);
        __st7735_deselect(self);
    }
    return result;
}

// Write SPI data
static code_t __st7735_write_data(st7735_t *self, void *data, len_t len) {
    return __st7735_display_write_data(&self->base, data, len);
}

static code_t __st7735_write_byte(st7735_t *self, byte_t data) {
    return __st7735_write_data(self, &data, 1);
}


/*******************************************************************************
function:
	Setting backlight
parameter	:
	  value : Range 0~1000   Duty cycle is value/1000	
*******************************************************************************/
code_t st7735_set_backlight(st7735_t *self, float value) {
    // TODO: pwm controlled
	// DEV_Set_PWM(Value);
    if (self->backlight_pwm != NULL) {
        value = clampf(value, 0.0f, 1.0f);

        return pwmout_set_duty_cycle(self->backlight_pwm, UINT16_MAX * value);
    }

    return error(CODE_RESOURCE_UNAVAILABLE, "backlight_pwm was never set for st7735");
}

static code_t __st7735_display_set_backlight(display_t *display, float value) {
    return st7735_set_backlight(display->impl, value);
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

static void __st7735_set_rotation(st7735_t *self, display_rotation_t r, bool send_cmd) {
    self->base.rotation = r % 4;

    switch (self->base.rotation) {
        case DISPLAY_ROTATION_0:
            self->base.madctl.mx = true;
            self->base.madctl.my = true;
            self->base.madctl.mv = false;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MY | ST7735_MADCTL_RGB;
            self->base.surface.rect.br = (pt2_t){ .x = self->base.width, .y = self->base.height };
            self->base.win.xstart = self->base.win.colstart;
            self->base.win.ystart = self->base.win.rowstart;
            break;
        case DISPLAY_ROTATION_90:
            self->base.madctl.mx = false;
            self->base.madctl.my = true;
            self->base.madctl.mv = true;
            self->base.surface.rect.br = (pt2_t){ .x = self->base.height, .y = self->base.width };
            // madctl = ST7735_MADCTL_MY | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            self->base.win.ystart = self->base.win.colstart;
            self->base.win.xstart = self->base.win.rowstart;
            break;
        case DISPLAY_ROTATION_180:
            self->base.madctl.mx = false;
            self->base.madctl.my = false;
            self->base.madctl.mv = false;
            // madctl = ST7735_MADCTL_RGB;
            self->base.surface.rect.br = (pt2_t){ .x = self->base.width, .y = self->base.height };
            self->base.win.xstart = self->base.win.colstart;
            self->base.win.ystart = self->base.win.rowstart;
            break;
        case DISPLAY_ROTATION_270:
            self->base.madctl.mx = true;
            self->base.madctl.my = false;
            self->base.madctl.mv = true;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            self->base.surface.rect.br = (pt2_t){ .x = self->base.height, .y = self->base.width };
            self->base.win.ystart = self->base.win.colstart;
            self->base.win.xstart = self->base.win.rowstart;
            break;
    }

    // self->base.win.xstart = (ST7735_DRIVER_WIDTH - rect_width(&self->base.surface.rect)) / 2;
    // self->base.win.ystart = (ST7735_DRIVER_HEIGHT - rect_height(&self->base.surface.rect)) / 2;

    if (self->base.madctl.mv) {
        // flip horizontal/vertical orientation
        self->base.win.xstart = (ST7735_DRIVER_HEIGHT - self->base.height) / 2;
        self->base.win.ystart = (ST7735_DRIVER_WIDTH - self->base.width) / 2;
    } else {
        self->base.win.xstart = (ST7735_DRIVER_WIDTH - self->base.width) / 2;
        self->base.win.ystart = (ST7735_DRIVER_HEIGHT - self->base.height) / 2;
    }

    if (send_cmd) {
        __st7735_write_cmd(self, ST7735_MADCTL);
        __st7735_write_byte(self, st7735_madctl_to_reg(self->base.madctl));
    }
}

void st7735_set_rotation(st7735_t *self, display_rotation_t r) {
    __st7735_set_rotation(self, r, true);
}


static code_t __st7735_display_set_rotation(display_t *self, display_rotation_t r) {
    st7735_set_rotation((st7735_t*)self->impl, r);
    return CODE_SUCCESS;
}

void st7735_dispose(st7735_t *self) {
    if (self->backlight_pwm != NULL) {
        pwmout_dispose(self->backlight_pwm);
        mem.free(self->backlight_pwm);
        self->backlight_pwm = NULL;
    }
}