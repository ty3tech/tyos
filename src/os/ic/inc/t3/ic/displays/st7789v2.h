// https://github.com/bablokb/pic-st7735

#pragma once

#include "t3/core.h"
#include "t3/ic/displays/display.h"
#include "t3/gui/canvas.h"
#include "t3/io/spi.h"
#include "t3/io/pwm.h"


#if OS_CAPS(IC_DISPLAYS_ST7789v2)


#define TFT_ENABLE_ALL 1
#define ST7789v2_DRIVER_WIDTH 240
#define ST7789v2_DRIVER_HEIGHT 320


extern display_driver_t display_driver_st7789v2;

// typedef enum {
//     ST7735_MEM_DIR_INCREMENT = 0,
//     ST7735_MEM_DIR_DECREMENT = 1
// } st7735_mem_dir_t;

// typedef enum {
//     ST7735_SCAN_DIR_DECREMENT = 0,
//     ST7735_SCAN_DIR_INCREMENT = 1
// } st7735_scan_dir_t;

// typedef enum {
//     ST7735_COLOR_ORDER_RGB = 0,
//     ST7735_COLOR_ORDER_BGR = 1,
// } st7735_color_order_t;

typedef struct {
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
} st7789v2_madctl_t;

typedef struct {
    display_t *display;
#if HAL_CAPS(PWM_OUT)
    pwmout_t *backlight_pwm;
#endif
    st7789v2_madctl_t madctl;
} st7789v2_t;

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

// #define ST7735_NOP 0x00
// #define ST7735_SWRESET 0x01
// #define ST7735_RDDID 0x04
// #define ST7735_RDDST 0x09
// #define ST7735_SLPIN 0x10
// #define ST7735_SLPOUT 0x11
// #define ST7735_PTLON 0x12
// #define ST7735_NORON 0x13
// #define ST7735_INVOFF 0x20
// #define ST7735_INVON 0x21
// #define ST7735_DISPOFF 0x28
// #define ST7735_DISPON 0x29
// #define ST7735_CASET 0x2A
// #define ST7735_RASET 0x2B
// #define ST7735_RAMWR 0x2C
// #define ST7735_RAMRD 0x2E
// #define ST7735_PTLAR 0x30
// #define ST7735_VSCRDEF 0x33
// #define ST7735_COLMOD 0x3A
#define ST7789v2_MADCTL 0x36
// #define ST7735_MADCTL_MY 0x80
// #define ST7735_MADCTL_MX 0x40
// #define ST7735_MADCTL_MV 0x20
// #define ST7735_MADCTL_ML 0x10
// #define ST7735_MADCTL_RGB 0x00
// #define ST7735_VSCRSADD 0x37
// #define ST7735_FRMCTR1 0xB1
// #define ST7735_FRMCTR2 0xB2
// #define ST7735_FRMCTR3 0xB3
// #define ST7735_INVCTR 0xB4
// #define ST7735_DISSET5 0xB6
// #define ST7735_PWCTR1 0xC0
// #define ST7735_PWCTR2 0xC1
// #define ST7735_PWCTR3 0xC2
// #define ST7735_PWCTR4 0xC3
// #define ST7735_PWCTR5 0xC4
// #define ST7735_VMCTR1 0xC5
// #define ST7735_RDID1 0xDA
// #define ST7735_RDID2 0xDB
// #define ST7735_RDID3 0xDC
// #define ST7735_RDID4 0xDD
// #define ST7735_PWCTR6 0xFC
// #define ST7735_GMCTRP1 0xE0
// #define ST7735_GMCTRN1 0xE1

#define LCD_ASCII_OFFSET 0x20 // 0x20, ASCII character for Space, The font table starts with this character





#if OS_CAPS(IO_SPI)
code_t st7789v2_spi_init(display_t *display, spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst,
                       io_pin_t *blk, display_rotation_t rot, size2_t *resolution);
#endif
// code_t st7735_spi_init2(st7735_t *self, spi_bus_t *spi, pin_number_t sck_pin, pin_number_t sda_pin, pin_number_t cs_pin);
// display_madctl_t st7735_madctl_from_reg(uint8_t reg);
// uint8_t st7735_madctl_to_reg(display_madctl_t madctl);
// code_t st7735_init(st7735_t *self, display_dim_t width,
//     display_dim_t height, display_rotation_t r, spi_bus_t *spi, io_pin_t *dc,
//     io_pin_t *rst, io_pin_t *blk);
// void st7735_set_rotation(st7735_t *self, display_rotation_t r);
// code_t st7735_set_backlight(st7735_t *self, float value);
// code_t st7735_reset(st7735_t *self);
void st7789v2_dispose(st7789v2_t *self);

#endif