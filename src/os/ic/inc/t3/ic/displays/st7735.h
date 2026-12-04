// https://github.com/bablokb/pic-st7735

#pragma once

#include "t3/core.h"
#include "t3/ic/displays/display.h"
#include "t3/gui/canvas.h"
#include "t3/io/spi.h"
#include "t3/io/pwm.h"
#include "t3/ic/displays/st77x.h"


#if OS_CAPS(IC_DISPLAYS_ST7735)


#define TFT_ENABLE_ALL 1
#define ST7735_DRIVER_WIDTH 132
#define ST7735_DRIVER_HEIGHT 162



static byte_t __st7735_init_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_SEQ(DBUS_SEQ_RESET),

    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(10),
    DBUS_PIN_LOW(DBUS_PINS_RST),
    DBUS_DLY(10),
    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(10),

    // DBUS_C(0x01), // software reset
    // DBUS_DLY(120),

    DBUS_C(0x11), // Sleep exit
    DBUS_DLY(120),


    // DBUS_C(0x20), // display inversion off
    DBUS_C(0x21), // display inversion on

    DBUS_CAAA(0xB1, 0x05, 0x3A, 0x3A), // frame rate control - normal mode
    DBUS_CAAA(0xB2, 0x05, 0x3A, 0x3A), // frame rate control - idle mode / 8-colors
    DBUS_CVA(0xB3, 6, 0x05, 0x3A, 0x3A, 0x05, 0x3A, 0x3A), // frame rate control - partial mode + full colors

    DBUS_CA(0xB4, 0x03), // display inversion control

    DBUS_CAAA(0x0C0, 0x62, 0x02, 0x04), // power control 1
    // DBUS_CAAA(0x0C0, 0x1c, 0x1c, 0x04), // power control 1
    DBUS_CA(0xC1, 0xC0),        // power control 2
    DBUS_CAA(0xC2, 0x0D, 0x00), // power control 3 - op-amp current normal mode
    // DBUS_CAA(0xC2, 0x36, 0x00),         // power control 3 - op-amp current normal mode
    DBUS_CAA(0xC3, 0x8D, 0x6A), // power control 4 - op-amp current idle mode, full color
    // DBUS_CAA(0xC3, 0x89, 0x6A),         // power control 4 - op-amp current idle mode, 8 colors
    DBUS_CAA(0xC4, 0x8D, 0xEE), // power control 5 - op-amp current partial mode, full color
    // DBUS_CAA(0xC4, 0x9b, 0xEE),         // power control 5 - op-amp current partial mode, full color
    DBUS_CA(0xC5, 0x0E), // VCOM control 1
                         // Gamma (‘+’polarity) Correction Characteristics Setting
    DBUS_CVA(0xE0, 16,
        0x10, 0x0E, 0x02, 0x03,
        0x0E, 0x07, 0x02, 0x07,
        0x0A, 0x12, 0x27, 0x37,
        0x00, 0x0D, 0x0E, 0x10),
    //   // Gamma (‘-’polarity) Correction Characteristics Setting
    DBUS_CVA(0xE1, 16,
        0x10, 0x0E, 0x03, 0x03,
        0x0F, 0x06, 0x02, 0x08,
        0x0A, 0x13, 0x26, 0x36,
        0x00, 0x0D, 0x0E, 0x10),
    DBUS_CA(0x3A, 0x05), // // interface pixel format - RGB565
    // DBUS_CIA(0x36, 0xA8),   // Memory Data Access Control (madctl)
    DBUS_CIA(0x36, 0),   // Memory Data Access Control (madctl)
    // DBUS_IA(0),
    // 7  6  5  4  3   2  1  0
    // MY MX MV ML RGB MH -- --
    // MY: row address order
    // MX: column address order
    // MV: row/column exchange
    // ML: vertical refresh order | 0=top to bottom | 1=bottom to top
    // RGB: color order | 0=RGB | 1=BGR
    // MH: horizontal refresh order | 0=left to right | 1=right to left
    // __st7735_write_byte(self, st7735_madctl_to_reg(self->base.madctl)),
    // __st7735_write_byte(self, 0xA8),

    // display on
    DBUS_C(0x29),

    DBUS_END_SEQ()};

static byte_t __st7735_set_addr_win_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_CIVA(0x2A, 0, 4), // set column address
    // DBUS_IVA(0, 4),
    // DBUS_OP_DATA_ARG, // xstart
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    // DBUS_OP_DATA_ARG, // xend
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    DBUS_CIVA(0x2B, 4, 4), // set page address
    // DBUS_IVA(4, 4),
    // DBUS_OP_DATA_ARG, // ystart
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    // DBUS_OP_DATA_ARG, // yend
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    DBUS_C(0x2C), // write to RAM

    DBUS_END_SEQ()
};

// static code_t __st7735_display_set_addr_win(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h) {
// // void __st7735_set_addr_win(st7735_t *self, uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
//     // this driver natively supports resolutions up to 132x162
//     // not all displays are this size, so offset indicates the difference
//     // between the display size and driver size so that the screen
//     // is always centered.

//     // also, for some reason these commands take 16bit values even though the
//     // driver doesn't support dimensions over 8bit... so we could shift the
//     // first byte >> 8 for good measure but, is should effectively always be 0.

//     // st7735_t *self = display->impl;

//     __st7735_write_cmd(self, ST7735_CASET);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, x0 + self->base.win.xstart);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, (x0 + (w - 1)) + self->base.win.xstart);
//     __st7735_write_cmd(self, ST7735_RASET);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, y0 + self->base.win.ystart);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, (y0 + (h - 1)) + self->base.win.ystart);
//     __st7735_write_cmd(self, ST7735_RAMWR); // Write to RAM

//     return CODE_SUCCESS;
// }

extern display_driver_t display_driver_st7735;

typedef enum
{
    ST7735_MEM_DIR_INCREMENT = 0,
    ST7735_MEM_DIR_DECREMENT = 1
} st7735_mem_dir_t;

typedef enum
{
    ST7735_SCAN_DIR_DECREMENT = 0,
    ST7735_SCAN_DIR_INCREMENT = 1
} st7735_scan_dir_t;

typedef enum
{
    ST7735_COLOR_ORDER_RGB = 0,
    ST7735_COLOR_ORDER_BGR = 1,
} st7735_color_order_t;

typedef struct
{
    // mirror y-axis memory. 0=NORMAL | 1=MIRROR
    bool my;
    // mirror x-axis memory. 0=NORMAL | 1=MIRROR
    bool mx;
    // exchange x/y axis memory, orientation flip. 0=NORMAL | 1=FLIP
    bool mv;
    // line/x-axis scan order. 0=top to bottom | 1=bottom to top
    bool ml;
    // rgb/bgr bit order. 0=RGB | 1=BGR
    bool rgb;
    // col/y-axis scan order. 0=left to right | 1=right to left
    bool mh;
} st7735_madctl_t;

typedef struct
{
    display_t *display;
#if HAL_CAPS(PWM_OUT)
    pwmout_t *backlight_pwm;
#endif
    st7735_madctl_t madctl;
} st7735_t;

#if defined _PTC
#include "picconfig.h"
#endif

#if defined TFT_ENABLE_FONTS
#if !defined TFT_ENABLE_TEXT
#define TFT_ENABLE_TEXT
#endif
#if !defined PROGMEM
#define PROGMEM
#endif
#endif

#if defined TFT_ENABLE_ALL
#if !defined TFT_ENABLE_SHAPES
#define TFT_ENABLE_SHAPES
#endif
#if !defined TFT_ENABLE_SCROLL
#define TFT_ENABLE_SCROLL
#endif
#if !defined TFT_ENABLE_TEXT
#define TFT_ENABLE_TEXT
#endif
#if !defined TFT_ENABLE_ROTATE
#define TFT_ENABLE_ROTATE
#endif
#endif

#define ST7735_NOP 0x00
#define ST7735_SWRESET 0x01
#define ST7735_RDDID 0x04
#define ST7735_RDDST 0x09
#define ST7735_SLPIN 0x10
#define ST7735_SLPOUT 0x11
#define ST7735_PTLON 0x12
#define ST7735_NORON 0x13
#define ST7735_INVOFF 0x20
#define ST7735_INVON 0x21
#define ST7735_DISPOFF 0x28
#define ST7735_DISPON 0x29
#define ST7735_CASET 0x2A
#define ST7735_RASET 0x2B
#define ST7735_RAMWR 0x2C
#define ST7735_RAMRD 0x2E
#define ST7735_PTLAR 0x30
#define ST7735_VSCRDEF 0x33
#define ST7735_COLMOD 0x3A
#define ST7735_MADCTL 0x36
#define ST7735_MADCTL_MY 0x80
#define ST7735_MADCTL_MX 0x40
#define ST7735_MADCTL_MV 0x20
#define ST7735_MADCTL_ML 0x10
#define ST7735_MADCTL_RGB 0x00
#define ST7735_VSCRSADD 0x37
#define ST7735_FRMCTR1 0xB1
#define ST7735_FRMCTR2 0xB2
#define ST7735_FRMCTR3 0xB3
#define ST7735_INVCTR 0xB4
#define ST7735_DISSET5 0xB6
#define ST7735_PWCTR1 0xC0
#define ST7735_PWCTR2 0xC1
#define ST7735_PWCTR3 0xC2
#define ST7735_PWCTR4 0xC3
#define ST7735_PWCTR5 0xC4
#define ST7735_VMCTR1 0xC5
#define ST7735_RDID1 0xDA
#define ST7735_RDID2 0xDB
#define ST7735_RDID3 0xDC
#define ST7735_RDID4 0xDD
#define ST7735_PWCTR6 0xFC
#define ST7735_GMCTRP1 0xE0
#define ST7735_GMCTRN1 0xE1

#define LCD_ASCII_OFFSET 0x20 // 0x20, ASCII character for Space, The font table starts with this character

#if OS_CAPS(IO_SPI)
code_t st7735_spi4_init(display_t *display, spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst,
                       io_pin_t *blk, display_config_t *config);
#endif
// code_t st7735_spi_init2(st7735_t *self, spi_bus_t *spi, pin_number_t sck_pin, pin_number_t sda_pin, pin_number_t cs_pin);
// display_madctl_t st7735_madctl_from_reg(uint8_t reg);
// uint8_t st7735_madctl_to_reg(display_madctl_t madctl);
// code_t st7735_init(st7735_t *self, display_dim_t width,
//     display_dim_t height, drawing_surface_rotation_t r, spi_bus_t *spi, io_pin_t *dc,
//     io_pin_t *rst, io_pin_t *blk);
// void st7735_set_rotation(st7735_t *self, drawing_surface_rotation_t r);
// code_t st7735_set_backlight(st7735_t *self, float value);
// code_t st7735_reset(st7735_t *self);
void st7735_dispose(st7735_t *self);

#endif