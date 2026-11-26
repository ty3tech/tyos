// https://github.com/bablokb/pic-st7735

#pragma once

#include "t3/core.h"
#include "t3/ic/displays/display.h"
#include "t3/gui/canvas.h"
#include "t3/io/spi.h"
#include "t3/io/pwm.h"
#include "t3/ic/displays/st77x.h"


#if OS_CAPS(IC_DISPLAYS_ST7789v2)


#define TFT_ENABLE_ALL 1
#define ST7789v2_DRIVER_WIDTH 240
#define ST7789v2_DRIVER_HEIGHT 320
#define ST7789v2_MAX_BAUDRATE FREQ_MHZ(40)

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
    bool bgr;
    // col/y-axis scan order. 0=left to right | 1=right to left
    bool mh;
} st7789v2_madctl_t;

// The default initialization value for the MADCTL register
// This corresponds to no mirroring, no axis exchange, RGB order, and normal scan directions.
// It is used during the initial display setup.
// 0bMYMXMVMLBGRMH
// M: Mirror, B: BGR order, H: Horizontal scan order
// Example: 0b00000000 means all features are in their default state.
// This macro can be used to reset the MADCTL register to its default state.
// The default initialization value is used to set the MADCTL register to its default state during display initialization.
#define ST7789v2_MADCTL_DEF 0b00000000

typedef struct {
    display_t *display;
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


#define ST7789_NOP 0x00        // No Operation
#define ST7789_SWRESET 0x01    // Software Reset
#define ST7789_RDDID 0x04      // Read Display ID
#define ST7789_RDDST 0x09      // Read Display Status
#define ST7789_RDDPM 0x0A      // Read Display Power Mode
#define ST7789_RDDMADCTL 0x0B  // Read Display MADCTL
#define ST7789_RDDCOLMOD 0x0C  // Read Display Pixel Format
#define ST7789_RDDIM 0x0D      // Read Display Image Mode
#define ST7789_RDDSM 0x0E      // Read Display Signal Mod
#define ST7789_RDDSDR 0x0F     // Read Display Self-Diagnostic Result
#define ST7789_SLPIN 0x10      // Sleep in
#define ST7789_SLPOUT 0x11     // Sleep Out
#define ST7789_PTLON 0x12      // Partial Display Mode On
#define ST7789_NORON 0x13      // Normal Display Mode On
#define ST7789_INVOFF 0x20     // Display Inversion Off
#define ST7789_INVON 0x21      // Display Inversion On
#define ST7789_GAMSET 0x26     // Gamma Set
#define ST7789_DISPOFF 0x28    // Display Off
#define ST7789_DISPON 0x29     // Display On
#define ST7789_CASET 0x2A      // Column Address Set
#define ST7789_RASET 0x2B      // Row Address Set
#define ST7789_RAMWR 0x2C      // Memory Write
#define ST7789_RAMRD 0x2E      // Memory Read
#define ST7789_PTLAR 0x30      // Partial Area
#define ST7789_VSCRDEF 0x33    // Vertical Scrolling Definition
#define ST7789_TEOFF 0x34      // Tearing Effect Line Off
#define ST7789_TEON 0x35       // Tearing Effect Line On
#define ST7789_MADCTL 0x36     // Memory Data Access Control
#define ST7789_VSCSAD 0x37     // Vertical Scroll Start Address of RAM
#define ST7789_IDMOFF 0x38     // Idle Mode Off
#define ST7789_IDMON 0x39      // Idle Mode On
#define ST7789_COLMOD 0x3A     // Interface Pixel Format
#define ST7789_WRMEMC 0x3C     // Write Memory Continue
#define ST7789_RDMEMC 0x3E     // Read Memory Continue
#define ST7789_STE 0x44        // Set Tear Scanline
#define ST7789_GSCAN 0x45      // Get Scanline
#define ST7789_WRDISBV 0x51    // Write Display Brightness
#define ST7789_RDDISBV 0x52    // Read Display Brightness Value
#define ST7789_WRCTRLD 0x53    // Write CTRL Display
#define ST7789_RDCTRLD 0x54    // Read CTRL Value Display
#define ST7789_WRCACE 0x55     // Write Content Adaptive Brightness Control and Color Enhancement
#define ST7789_RDCABC 0x56     // Read Content Adaptive Brightness Control
#define ST7789_WRCABCMB 0x5E   // Write CABC Minimum Brightnes
#define ST7789_RDCABCMB 0x5F   // Read CABC Minimum Brightnes
#define ST7789_RDABCSDR 0x68   // Read Automatic Brightness Control Self-Diagnostic Result
#define ST7789_RDID1 0xDA      // Read ID1
#define ST7789_RDID2 0xDB      // Read ID2
#define ST7789_RDID3 0xDC      // Read ID3
#define ST7789_RAMCTRL 0xB0    // RAM Control
#define ST7789_RGBCTRL 0xB1    // RGB Interface Control
#define ST7789_PORCTRL 0xB2    // Porch Setting
#define ST7789_FRCTRL1 0xB3    // Frame Rate Control 1 (In partial mode/ idle colors)
#define ST7789_PARCTRL 0xB5    // Partial mode Control
#define ST7789_GCTRL 0xB7      // Gate Control
#define ST7789_GTADJ 0xB8      // Gate On Timing Adjustment
#define ST7789_DGMEN 0xBA      // Digital Gamma Enable
#define ST7789_VCOMS 0xBB      // VCOMS Setting
#define ST7789_LCMCTRL 0xC0    // LCM Control
#define ST7789_IDSET 0xC1      // ID Code Setting
#define ST7789_VDVVRHEN 0xC2   // VDV and VRH Command Enable
#define ST7789_VRHS 0xC3       // VRH Set
#define ST7789_VDVS 0xC4       // VDV Set
#define ST7789_VCMOFSET 0xC5   // VCOMS Offset Set
#define ST7789_FRCTRL2 0xC6    // Frame Rate Control in Normal Mode
#define ST7789_CABCCTRL 0xC7   // CABC Control
#define ST7789_REGSEL1 0xC8    // Register Value Selection 1
#define ST7789_REGSEL2 0xCA    // Register Value Selection
#define ST7789_PWMFRSEL 0xCC   // PWM Frequency Selection
#define ST7789_PWCTRL1 0xD0    // Power Control 1
#define ST7789_VAPVANEN 0xD2   // Enable VAP/VAN signal output
#define ST7789_CMD2EN 0xDF     // Command 2 Enable
#define ST7789_PVGAMCTRL 0xE0  // Positive Voltage Gamma Control
#define ST7789_NVGAMCTRL 0xE1  // Negative Voltage Gamma Control
#define ST7789_DGMLUTR 0xE2    // Digital Gamma Look-up Table for Red
#define ST7789_DGMLUTB 0xE3    // Digital Gamma Look-up Table for Blue
#define ST7789_GATECTRL 0xE4   // Gate Control
#define ST7789_SPI2EN 0xE7     // SPI2 Enable
#define ST7789_PWCTRL2 0xE8    // Power Control 2
#define ST7789_EQCTRL 0xE9     // Equalize time control
#define ST7789_PROMCTRL 0xEC   // Program Mode Control
#define ST7789_PROMEN 0xFA     // Program Mode Enable
#define ST7789_NVMSET 0xFC     // NVM Setting
#define ST7789_PROMACT 0xFE    // Program action

// Flags for ST7789_MADCTL
#define ST7789_MADCTL_MY 0x80
#define ST7789_MADCTL_MX 0x40
#define ST7789_MADCTL_MV 0x20
#define ST7789_MADCTL_ML 0x10
#define ST7789_MADCTL_RGB 0x00
#define ST7789_MADCTL_BGR 0x08
#define ST7789_MADCTL_MH 0x04
#define ST7789_MADCTL_SS 0x02
#define ST7789_MADCTL_GS 0x01

#define ST7789_MADCTL_COLOR_ORDER ST7789_MADCTL_RGB

#define ST7789_COLMOD_65K   0b01010000
#define ST7789_COLMOD_262K  0b01100000
#define ST7789_COLMOD_24BIT 0b00000111
#define ST7789_COLMOD_18BIT 0b00000110
#define ST7789_COLMOD_16BIT 0b00000101
#define ST7789_COLMOD_12BIT 0b00000100

inline byte_t st7789_colmod(color_mode_t color_mode) {
    switch (color_mode_bitdepth(color_mode)) {
        case 16: return ST7789_COLMOD_16BIT;
        case 18: return ST7789_COLMOD_18BIT;
        case 12: return ST7789_COLMOD_12BIT;
        default: return ST7789_COLMOD_16BIT; // default to 16-bit if unknown
    }
}

#if OS_CAPS(IO_SPI)
// initalize the display using 4-line serial interface (SPI4). D/C pin is used to distinguish between data/parameter and command bytes.
code_t st7789v2_spi4_init(st7789v2_t *self, display_t *display, spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst,
                       io_pin_t *blk, display_config_t *config);
// initalize the display using 3-line serial interface (SPI3). D/C pin is not used, instead it is a leading
// bit send before each data/command byte transmission
code_t st7789v2_spi3_init(st7789v2_t *self, display_t *display, spi_slave_t *spi_slave, io_pin_t *rst,
                       io_pin_t *blk, display_config_t *config);
#endif

// generic initialization method that assumes the provided config is already properly set up 
// and will produce a functional display. Normally, call an interface-specific create/init 
// function instead to ensure proper initialization of the display.
code_t st7789v2_init(st7789v2_t *self, display_t *display, io_pin_t *blk, display_config_t *config);
void st7789v2_dispose(st7789v2_t *self);

#endif