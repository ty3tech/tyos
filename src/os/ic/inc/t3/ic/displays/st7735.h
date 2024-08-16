// https://github.com/bablokb/pic-st7735

#pragma once


#include "t3/core.h"
#include "t3/ic/displays/display.h"
#include "t3/gui/canvas.h"
#include "t3/io/spi.h"
#include "t3/io/pwm.h"


#define TFT_ENABLE_ALL 1
#define ST7735_DRIVER_WIDTH 132
#define ST7735_DRIVER_HEIGHT 162


typedef enum {
    ST7735_PCB_GREEN,
    ST7735_PCB_RED,
    ST7735_PCB_BLACK,
    ST7735_PCB_GENERIC,
} st7735_pcb_type_t;

typedef enum {
    ST7735_MEM_DIR_INCREMENT = 0,
    ST7735_MEM_DIR_DECREMENT = 1
} st7735_mem_dir_t;

typedef enum {
    ST7735_SCAN_DIR_DECREMENT = 0,
    ST7735_SCAN_DIR_INCREMENT = 1
} st7735_scan_dir_t;

typedef enum {
    ST7735_COLOR_ORDER_RGB = 0,
    ST7735_COLOR_ORDER_BGR = 1,
} st7735_color_order_t;

typedef struct {
    st7735_mem_dir_t row_addr_order;
    st7735_mem_dir_t col_addr_order;
    bool row_col_exchange;
    st7735_scan_dir_t vscan_dir;
    st7735_scan_dir_t hscan_dir;
    st7735_color_order_t color_order;
} st7735_madctl_t;

typedef struct {
    display_t base;
    st7735_pcb_type_t pcb_type;
    io_pin_t *dc;
    io_pin_t *cs;
    io_pin_t *rst;
    pwmout_t *backlight_pwm;
    pt2_t win_offset;
    st7735_madctl_t madctl;
    bool _wrap;
    uint8_t _colstart;
    uint8_t _rowstart;
    uint8_t _rotation;
    uint8_t _xstart;
    uint8_t _ystart;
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


#define ST7735_NOP     0x00
#define ST7735_SWRESET 0x01
#define ST7735_RDDID   0x04
#define ST7735_RDDST   0x09
#define ST7735_SLPIN   0x10
#define ST7735_SLPOUT  0x11
#define ST7735_PTLON   0x12
#define ST7735_NORON   0x13
#define ST7735_INVOFF  0x20
#define ST7735_INVON   0x21
#define ST7735_DISPOFF 0x28
#define ST7735_DISPON  0x29
#define ST7735_CASET   0x2A
#define ST7735_RASET   0x2B
#define ST7735_RAMWR   0x2C
#define ST7735_RAMRD   0x2E
#define ST7735_PTLAR   0x30
#define ST7735_VSCRDEF 0x33
#define ST7735_COLMOD  0x3A
#define ST7735_MADCTL  0x36
#define ST7735_MADCTL_MY 0x80
#define ST7735_MADCTL_MX 0x40
#define ST7735_MADCTL_MV 0x20
#define ST7735_MADCTL_ML 0x10
#define ST7735_MADCTL_RGB 0x00
#define ST7735_VSCRSADD 0x37
#define ST7735_FRMCTR1 0xB1
#define ST7735_FRMCTR2 0xB2
#define ST7735_FRMCTR3 0xB3
#define ST7735_INVCTR  0xB4
#define ST7735_DISSET5 0xB6
#define ST7735_PWCTR1  0xC0
#define ST7735_PWCTR2  0xC1
#define ST7735_PWCTR3  0xC2
#define ST7735_PWCTR4  0xC3
#define ST7735_PWCTR5  0xC4
#define ST7735_VMCTR1  0xC5
#define ST7735_RDID1   0xDA
#define ST7735_RDID2   0xDB
#define ST7735_RDID3   0xDC
#define ST7735_RDID4   0xDD
#define ST7735_PWCTR6  0xFC
#define ST7735_GMCTRP1 0xE0
#define ST7735_GMCTRN1 0xE1



#define LCD_ASCII_OFFSET 0x20 //0x20, ASCII character for Space, The font table starts with this character



code_t st7735_spi_init(spi_t *spi, pin_number_t sck_pin, pin_number_t sda_pin);
st7735_madctl_t st7735_madctl(st7735_mem_dir_t row_addr_order, st7735_mem_dir_t col_addr_order,  bool row_col_exchange,
    st7735_scan_dir_t vscan_dir, st7735_scan_dir_t hscan_dir, st7735_color_order_t color_order);
st7735_madctl_t st7735_madctl_from_reg(uint8_t reg);
static uint8_t st7735_madctl_to_reg(st7735_madctl_t madctl);
code_t st7735_init(st7735_t *self, st7735_pcb_type_t pcb_type, display_dim_t width,
    display_dim_t height, st7735_madctl_t madctl, stream_t *io, io_pin_t *dc, io_pin_t *cs, 
    io_pin_t *rst, io_pin_t *blk);
void st7735_set_backlight(st7735_t *self, float value);
void st7735_reset(st7735_t *self);
void st7735_dispose(st7735_t *self);
