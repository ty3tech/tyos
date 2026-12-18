#pragma once

#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"
#include "t3/gui/canvas.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/perf.h"
#include "t3/ic/displays/display.h"
#include "t3/ic/displays/display_mgr.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/gui/canvas.h"
#include "t3/gui/color.h"
#include "t3/gui/fonts.h"
#if GUI_MODE_DEFAULT == GUI_MODE_IMMEDIATE
#include "t3/gui/nuklear.h"
#elif GUI_MODE_DEFAULT == GUI_MODE_RETAINED
#include "t3/gui/elements.h"
#endif


#define PROF_GROUP "DISPLAY_TEST"



typedef enum {
    DISPLAY_TEST_NONE = 0,
    DISPLAY_TEST_FLASH_FILL,
    DISPLAY_TEST_PIXEL_FLOOD,
    DISPLAY_TEST_SHAPES,
    DISPLAY_TEST_GUI,
    DISPLAY_TEST_LVGL,
    DISPLAY_TEST_FONTS,
    // shapes drawn with the canvas's float functions, relative to the surface size
    DISPLAY_TEST_REL_SHAPES,
    DISPLAY_TEST_INVALID
} display_test_type_t;


/*================= CONFIGURATION =================*/
/*=================================================*/

#define DISPLAY_TEST_MAX_SPI_DISPLAYS 2
#define DISPLAY_TEST_MAX_I2C_DISPLAYS 2



/*********************************/
/********* ST7735 ****************/
#define DISPLAY_ST7735_SPI0_SCK 2
#define DISPLAY_ST7735_SPI0_SDA 3
#define DISPLAY_ST7735_SPI0_RST 4
#define DISPLAY_ST7735_SPI0_CS 5
#define DISPLAY_ST7735_SPI0_DC 6
#define DISPLAY_ST7735_SPI0_BLK 7
#define DISPLAY_ST7735_SPI0_WIDTH 76
#define DISPLAY_ST7735_SPI0_HEIGHT 284
/********* ST7735 ****************/
/*********************************/



/*********************************/
/********* ST7789 ****************/
#define DISPLAY_ST7789_SCK(n) (n ? DISPLAY_ST7789_SPI1_SCK : DISPLAY_ST7789_SPI0_SCK)
#define DISPLAY_ST7789_SDA(n) (n ? DISPLAY_ST7789_SPI1_SDA : DISPLAY_ST7789_SPI0_SDA)
#define DISPLAY_ST7789_RST(n) (n ? DISPLAY_ST7789_SPI1_RST : DISPLAY_ST7789_SPI0_RST)
#define DISPLAY_ST7789_CS(n)  (n ? DISPLAY_ST7789_SPI1_CS  : DISPLAY_ST7789_SPI0_CS)
#define DISPLAY_ST7789_DC(n)  (n ? DISPLAY_ST7789_SPI1_DC  : DISPLAY_ST7789_SPI0_DC)
#define DISPLAY_ST7789_BLK(n) (n ? DISPLAY_ST7789_SPI1_BLK : DISPLAY_ST7789_SPI0_BLK)
#define DISPLAY_ST7789_WIDTH(n) (n ? DISPLAY_ST7789_SPI1_WIDTH : DISPLAY_ST7789_SPI0_WIDTH)
#define DISPLAY_ST7789_HEIGHT(n) (n ? DISPLAY_ST7789_SPI1_HEIGHT : DISPLAY_ST7789_SPI0_HEIGHT)
#define DISPLAY_ST7789_BLK_ACTIVE(n) (n ? DISPLAY_ST7789_SPI1_BLK_ACTIVE : DISPLAY_ST7789_SPI0_BLK_ACTIVE)
#define DISPLAY_ST7789_BLK_LEVEL(n) (n ? DISPLAY_ST7789_SPI1_BLK_LEVEL : DISPLAY_ST7789_SPI0_BLK_LEVEL)
#define DISPLAY_ST7789_BAUDRATE(n) (n ? DISPLAY_ST7789_SPI1_BAUDRATE : DISPLAY_ST7789_SPI0_BAUDRATE)
#define DISPLAY_ST7789_ROTATION(n) (n ? DISPLAY_ST7789_SPI1_ROTATION : DISPLAY_ST7789_SPI0_ROTATION)
#define DISPLAY_ST7789_INVERSION(n) (n ? DISPLAY_ST7789_SPI1_INVERSION : DISPLAY_ST7789_SPI0_INVERSION)

#define DISPLAY_ST7789_SPI0_SCK 2
#define DISPLAY_ST7789_SPI0_SDA 3
#define DISPLAY_ST7789_SPI0_RST 4
#define DISPLAY_ST7789_SPI0_CS 5
#define DISPLAY_ST7789_SPI0_DC 6
#define DISPLAY_ST7789_SPI0_BLK 7
#define DISPLAY_ST7789_SPI0_WIDTH 240
#define DISPLAY_ST7789_SPI0_HEIGHT 320
// this module's BLK pin lights the backlight when low, the reverse of its datasheet
#define DISPLAY_ST7789_SPI0_BLK_ACTIVE IO_PIN_ACTIVE_LOW
#define DISPLAY_ST7789_SPI0_BLK_LEVEL 1.0f
// not an IPS panel: true colours with inversion off
// SPI clock in Hz. 0 = the controller's maximum (40 MHz)
#define DISPLAY_ST7789_SPI0_BAUDRATE 0
// rotation with a frame buffer is broken (TODO.md 10b): leave at 0 until that is fixed
#define DISPLAY_ST7789_SPI0_ROTATION DRAWING_SURFACE_ROTATION_90
#define DISPLAY_ST7789_SPI0_INVERSION DISPLAY_INVERSION_OFF

#define DISPLAY_ST7789_SPI1_SCK 10
#define DISPLAY_ST7789_SPI1_SDA 11
#define DISPLAY_ST7789_SPI1_RST 12
#define DISPLAY_ST7789_SPI1_CS 13
#define DISPLAY_ST7789_SPI1_DC 14
#define DISPLAY_ST7789_SPI1_BLK 15
#define DISPLAY_ST7789_SPI1_WIDTH 135
#define DISPLAY_ST7789_SPI1_HEIGHT 240
#define DISPLAY_ST7789_SPI1_BLK_ACTIVE IO_PIN_ACTIVE_HIGH
#define DISPLAY_ST7789_SPI1_BLK_LEVEL 1.0f
// IPS panel: true colours with inversion on
// SPI clock in Hz. 0 = the controller's maximum (40 MHz)
#define DISPLAY_ST7789_SPI1_BAUDRATE 0
#define DISPLAY_ST7789_SPI1_ROTATION DRAWING_SURFACE_ROTATION_0
#define DISPLAY_ST7789_SPI1_INVERSION DISPLAY_INVERSION_ON

#define DISPLAY_ST7789_SCK(n) (n ? DISPLAY_ST7789_SPI1_SCK : DISPLAY_ST7789_SPI0_SCK)
#define DISPLAY_ST7789_SDA(n) (n ? DISPLAY_ST7789_SPI1_SDA : DISPLAY_ST7789_SPI0_SDA)
#define DISPLAY_ST7789_RST(n) (n ? DISPLAY_ST7789_SPI1_RST : DISPLAY_ST7789_SPI0_RST)
#define DISPLAY_ST7789_CS(n)  (n ? DISPLAY_ST7789_SPI1_CS  : DISPLAY_ST7789_SPI0_CS)
#define DISPLAY_ST7789_DC(n)  (n ? DISPLAY_ST7789_SPI1_DC  : DISPLAY_ST7789_SPI0_DC)
#define DISPLAY_ST7789_BLK(n) (n ? DISPLAY_ST7789_SPI1_BLK : DISPLAY_ST7789_SPI0_BLK)
#define DISPLAY_ST7789_WIDTH(n) (n ? DISPLAY_ST7789_SPI1_WIDTH : DISPLAY_ST7789_SPI0_WIDTH)
#define DISPLAY_ST7789_HEIGHT(n) (n ? DISPLAY_ST7789_SPI1_HEIGHT : DISPLAY_ST7789_SPI0_HEIGHT)
#define DISPLAY_ST7789_BLK_ACTIVE(n) (n ? DISPLAY_ST7789_SPI1_BLK_ACTIVE : DISPLAY_ST7789_SPI0_BLK_ACTIVE)
#define DISPLAY_ST7789_BLK_LEVEL(n) (n ? DISPLAY_ST7789_SPI1_BLK_LEVEL : DISPLAY_ST7789_SPI0_BLK_LEVEL)
#define DISPLAY_ST7789_BAUDRATE(n) (n ? DISPLAY_ST7789_SPI1_BAUDRATE : DISPLAY_ST7789_SPI0_BAUDRATE)
#define DISPLAY_ST7789_ROTATION(n) (n ? DISPLAY_ST7789_SPI1_ROTATION : DISPLAY_ST7789_SPI0_ROTATION)
#define DISPLAY_ST7789_INVERSION(n) (n ? DISPLAY_ST7789_SPI1_INVERSION : DISPLAY_ST7789_SPI0_INVERSION)
/********* ST7735 ****************/
/*********************************/




// BACKLIGHT
#define DISPLAY0_PIN_BLK 15
// RESET
#define DISPLAY0_PIN_RST 14
// SPI
#define DISPLAY0_SPI_INST 0
#define DISPLAY0_PIN_CS 13
#define DISPLAY0_PIN_SCK 10
#define DISPLAY0_PIN_MOSI 11
#define DISPLAY0_PIN_DC 12
// I2C
#define DISPLAY0_I2C_INST 0
#define DISPLAY0_PIN_SDA 20
#define DISPLAY0_PIN_SCL 21
#define DISPLAY0_I2C_ADDR 0x3c


// BACKLIGHT
#define DISPLAY_SPI1_BLK 15
// RESET
#define DISPLAY_SPI1_RST 10
// SPI
#define DISPLAY_SPI1_INST 1
#define DISPLAY_SPI1_CS 13
#define DISPLAY_SPI1_SCK 14
#define DISPLAY_SPI1_MOSI 11
#define DISPLAY_SPI1_DC 12
// I2C
#define DISPLAY1_I2C_INST 1
#define DISPLAY1_PIN_SDA 18
#define DISPLAY1_PIN_SCL 19
#define DISPLAY1_I2C_ADDR 0x3c


#define MAX_DISPLAY_COUNT 4

// BACKLIGHT
#define DISPLAY_PIN_BLK(n) (n ? DISPLAY_SPI1_BLK : DISPLAY0_PIN_BLK)
// RESET
#define DISPLAY_PIN_RST(n) (n ? DISPLAY_SPI1_RST : DISPLAY0_PIN_RST)
// SPI
#define DISPLAY_SPI_INST(n) (n ? DISPLAY_SPI1_INST : DISPLAY0_SPI_INST)
#define DISPLAY_PIN_CS(n) (n ? DISPLAY_SPI1_CS : DISPLAY0_PIN_CS)
#define DISPLAY_PIN_SCK(n) (n ? DISPLAY_SPI1_SCK : DISPLAY0_PIN_SCK)
#define DISPLAY_PIN_MOSI(n) (n ? DISPLAY_SPI1_MOSI : DISPLAY0_PIN_MOSI)
#define DISPLAY_PIN_DC(n) (n ? DISPLAY_SPI1_DC : DISPLAY0_PIN_DC)
// I2C
#define DISPLAY_I2C_INST(n) (n ? DISPLAY1_I2C_INST : DISPLAY0_I2C_INST)
#define DISPLAY_PIN_SDA(n) (n ? DISPLAY1_PIN_SDA : DISPLAY0_PIN_SDA)
#define DISPLAY_PIN_SCL(n) (n ? DISPLAY1_PIN_SCL : DISPLAY0_PIN_SCL)
#define DISPLAY_I2C_ADDR(n) (n ? DISPLAY1_I2C_ADDR : DISPLAY0_I2C_ADDR)
// the SSD1306 can only do 0 and 180 (see src/os/ic/displays/README.md)
#define DISPLAY_SSD1306_ROTATION DRAWING_SURFACE_ROTATION_0

#define CFG_MOD_FRAME_BUF_COUNT 1
#define CFG_MOD_USE_DMA 1
// set to 1 to run the ST7789 bring-up check in st7789_diag.c instead of the tests.
// it bypasses the display stack and uses the DISPLAY_ST7789_SPI0_* pins above.
#define CFG_MOD_ST7789_DIAG 0
// set to 1 to run the SSD1309 bring-up check in ssd1309_diag.c instead of the tests.
// it bypasses the display stack and the SPI peripheral: the DISPLAY_SPI1_* pins above
// are bit-banged as plain GPIO.
#define CFG_MOD_SSD1309_DIAG 0
// if multiple cores are available, enable this to run each display on it's own core,
// using round-robin assignment if there are more displays than cores
// requires multicore support in the HAL
#define CFG_MOD_MULTICORE 0
#define CFG_SHOW_FRAME_STATS 1


// TODO: turn some of this script into a "display_selector" module or template
// any module that uses displays is likely to copy a lot of this logic

#define DISPLAY_TESTS_AVAILABLE { \
    DISPLAY_TEST_LVGL, \
    DISPLAY_TEST_FLASH_FILL, \
    DISPLAY_TEST_PIXEL_FLOOD, \
    DISPLAY_TEST_SHAPES, \
    DISPLAY_TEST_REL_SHAPES, \
    DISPLAY_TEST_GUI, \
    DISPLAY_TEST_FONTS, \
}
#define DISPLAY_DRIVERS_AVAILABLE { DISPLAY_DRIVER_ST7789, DISPLAY_DRIVER_SSD1306, DISPLAY_DRIVER_SSD1306, DISPLAY_DRIVER_SSD1351 }
#define DISPLAY_BUS_INTERFACES { DISPLAY_BUS_INTERFACE_SPI4, DISPLAY_BUS_INTERFACE_I2C, DISPLAY_BUS_INTERFACE_I2C, DISPLAY_BUS_INTERFACE_SPI4 }
// max of 2 currently supported, but could be extended
#define DISPLAY_COUNT 4


#if DISPLAY_COUNT < 1
#error "DISPLAY_COUNT must be at least 1"
#elif DISPLAY_COUNT > MAX_DISPLAY_COUNT
#error "DISPLAY_COUNT must be at most MAX_DISPLAY_COUNT"
#endif

#define MAX_TEST_DURATION_SECONDS 20

/**************************/
/**************************/


typedef struct __display_tester display_tester_t;


typedef struct {
    uint8_t display_index;
    managed_display_t *mgd_display;
    canvas_t canvas;
    color_t fill_color;
    color_t stroke_color;
    index_t test_index;
    float fps;
    float dps;
    len_t dpf;
    frame_t frame_count;
    frame_t draw_count;
    float fb_progress;
    frame_t fb_finished_frames;
    time_base_t frame_elapsed;
    time_base_t test_elapsed;
} display_test_state_t;

typedef struct __display_tester {
    display_test_type_t test_type;
    display_test_state_t *state;
    code_t (*update)(display_tester_t *self);
    void (*dispose)(display_tester_t *self);
    event_t on_completed;
    void *context; 
    bool hide_draw_stats;
    bool is_enabled;
} display_tester_t;


typedef struct {
    module_t base;
    display_t display;
    display_test_state_t display_state[DISPLAY_COUNT];
    display_tester_t display_tests[DISPLAY_COUNT];
    index_t current_display_index;
} display_test_module_t;


extern display_test_module_t display_test_mod;

extern float fps;
extern float dps;
extern len_t dpf;
extern frame_t frame_count;
extern float elapsed_total;
extern color_t fill_color;


code_t display_test_init(module_t *self, module_reg_t *reg);
code_t display_test_get_streams(module_t *self, stream_t **send, stream_t **recv);
code_t display_test_start(module_t *self);
code_t display_test_update(module_t *self);
code_t display_test_stop(module_t *self);
code_t display_test_enable(module_t *self, bool enabled);


code_t flash_fill_test_init(display_tester_t *tester);
code_t px_flood_test_init(display_tester_t *tester);
code_t shapes_test_init(display_tester_t *tester);
code_t gui_test_init(display_tester_t *tester);
code_t font_test_init(display_tester_t *tester);
code_t rel_shapes_test_init(display_tester_t *tester);
code_t lvgl_test_init(display_tester_t *tester);

code_t simple_st7789_test();
#if CFG_MOD_ST7789_DIAG
code_t st7789_diag_init();
code_t st7789_diag_cycle();
#endif
#if CFG_MOD_SSD1309_DIAG
code_t ssd1309_diag_init();
code_t ssd1309_diag_cycle();
#endif

// void shape_test_init();
// void shape_test_update();

// void gui_test_init();
// void gui_test_update();

// void font_test_init();
// void font_test_update();