// goldmine of c display drivers
// https://github.com/olikraus/u8g2/tree/master/csrc

// https://github.com/olikraus/Ucglib_Arduino/tree/master

#pragma once


#include "t3/ic/displays/core.h"
#include "t3/ic/displays/display_driver.h"
#include "t3/core/stream.h"
#include "t3/core/time.h"
#include "t3/ic/displays/display_bus.h"
#include "t3/ic/displays/frame_buf.h"


#if OS_CAPS(IC_DISPLAYS)

#define DISPLAY_INIT_ARGS_LEN 16
#define CFG_IC_DISPLAYS_PX_BUF_MAX_STACK_SIZE 1024
#define CFG_IC_DISPLAYS_PX_BUF_ALWAYS_ALLOC 0 // if set to 1, will always use heap allocation for pixel buffers instead of stack allocation

typedef struct __display display_t;
typedef bool (*display_caps_t)(struct __display *display);

extern const display_caps_t display_caps_true;
extern const display_caps_t display_caps_false;



// typedef struct {
//     // mirror y-axis memory. 0=NORMAL | 1=MIRROR
//     bool my;
//     // mirror x-axis memory. 0=NORMAL | 1=MIRROR
//     bool mx;
//     // exchange x/y axis memory, orientation flip. 0=NORMAL | 1=FLIP
//     bool mv;
//     // line/x-axis scan order. 0=top to bottom | 1=bottom to top
//     bool ml;
//     // rgb/bgr bit order. 0=RGB | 1=BGR
//     bool rgb;
//     // col/y-axis scan order. 0=left to right | 1=right to left
//     bool mh;
// } display_madctl_t;


// TODO: do we need to store the column and row start separately from the x and y start?
// then don't appear to be used anywhere in the current implementation
typedef struct {
    pt1_t colstart;
    pt1_t rowstart;
    pt1_t xstart;
    pt1_t ystart;
} display_window_t;

typedef struct __display_state display_state_t;

typedef struct __display {
    display_driver_t *driver;
    display_bus_t bus;
    drawing_surface_t surface;
    // the native width of the display, before any transformations
    display_dim_t width;
    // the native height of the display, before any transformations
    display_dim_t height;
    // drawing_surface_rotation_t rotation;
    display_window_t win;
    display_addressing_mode_t addressing_mode;
    code_t (*set_addr_win)(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h);
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    size_t (*calc_frame_buf_size)(display_t *display);
    memblock_t (*alloc_frame_buf_bytes)(display_t *display);
    frame_buf_t *(*create_frame_buf)(display_t *display, frame_buf_config_t *config);
    code_t (*init_frame_buf)(display_t *display, frame_buf_t *frame_buf, frame_buf_config_t *config);
#endif
    code_t (*reset)(display_t *self);
    // TODO: start storing caps fields like these in a sub-structure for organization?
    // struct {
    //     display_caps_t can_scroll;
    //     display_caps_t can_rotate;
    //     display_caps_t can_set_backlight;
    // } caps;
    display_caps_t can_scroll;
    display_caps_t can_rotate;
    display_caps_t can_set_backlight;
    code_t (*set_rotation)(display_t *display, drawing_surface_rotation_t rot);
    code_t (*set_backlight)(display_t *display, float brightness);
    code_t (*set_color_mode)(display_t *display, color_mode_t color_mode);
    code_t (*get_serial_config)(display_t *display, serial_config_t *out_config);
    impl_t impl;
    display_state_t *state;
} display_t;

typedef struct {
    impl_t display_impl;
    drawing_surface_rotation_t rotation;
    size2_t *resolution;
    display_window_t *win;
    color_mode_t color_mode;
    display_addressing_mode_t addressing_mode;
    code_t (*set_rotation)(display_t *display, drawing_surface_rotation_t rot);
    code_t (*set_backlight)(display_t *display, float brightness);
    code_t (*set_color_mode)(display_t *display, color_mode_t color_mode);
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    size_t (*calc_frame_buf_size)(display_t *display);
    memblock_t (*alloc_frame_buf_bytes)(display_t *display);
    frame_buf_t *(*create_frame_buf)(display_t *display, frame_buf_config_t *config);
    code_t (*init_frame_buf)(display_t *display, frame_buf_t *frame_buf, frame_buf_config_t *config);
#endif
    code_t (*dispose)(display_t *display);
    byte_t *init_args;
    byte_t *(*get_init_args)(display_t *display, byte_t init_args_data[DISPLAY_INIT_ARGS_LEN]);
    code_t (*get_serial_config)(display_t *display, serial_config_t *out_config);
    display_bus_config_t bus_params;
} display_config_t;
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
#define DISPLAY_FRAME_BUF_CONFIG_DEFAULTS \
    .init_frame_buf = NULL, \
    .calc_frame_buf_size = NULL, \
    .alloc_frame_buf_bytes = NULL, \
    .create_frame_buf = NULL, \
    .init_frame_buf = NULL
#else
#define DISPLAY_FRAME_BUF_CONFIG_DEFAULTS
#endif
#define DISPLAY_CONFIG_DEFAULTS \
    .display_impl = NULL, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .addressing_mode = DISPLAY_ADDRESSING_MODE_DEFAULT, \
    .resolution = NULL, \
    .win = NULL, \
    .color_mode = COLOR_MODE_DEFAULT, \
    .set_rotation = NULL, \
    .set_backlight = NULL, \
    .init_frame_buf = NULL, \
    .set_color_mode = NULL, \
    DISPLAY_FRAME_BUF_CONFIG_DEFAULTS, \
    .dispose = NULL, \
    .init_args = NULL, \
    .get_init_args = NULL, \
    .get_serial_config = NULL, \
    .bus_params = { \
        .interface = DISPLAY_BUS_INTERFACE_UNKNOWN, \
        .impl = NULL, \
        .pins = NULL, \
    }

#define DISPLAY_CONFIG(...) ((display_config_t){ \
    DISPLAY_CONFIG_DEFAULTS, \
    __VA_ARGS__ \
})


#if OS_CAPS(IO_I2C)
code_t display_init_i2c(display_t *self, display_driver_t *driver, 
    i2c_dev_t *i2c_dev, io_pin_t *rst, display_config_t *params);
#endif

#if OS_CAPS(IO_SPI)
code_t display_init_spi4(display_t *self, display_driver_t *driver, 
    spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, display_config_t *params);
#endif

code_t display_init(display_t *self, display_driver_t *driver, display_config_t *params);
color_mode_t display_get_color_mode(display_t *self);
code_t display_set_color_mode(display_t *self, color_mode_t color_mode);
code_t display_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color);
code_t display_draw_px_alpha(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color, uint8_t alpha);
code_t display_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
code_t display_draw(display_t *self, rect2_t *area, byte_t *px_map);
drawing_surface_t *display_get_surface(display_t *self);
display_orientation_t display_get_native_orientation(display_t *display);
display_orientation_t display_get_orientation(display_t *display);
size2_t display_get_resolution(display_t *display);
pt2_t display_get_win_offset(display_t *self);
bounds2_t display_get_bounds(display_t *display);
drawing_surface_rotation_t display_get_rotation(display_t *display);
display_addressing_mode_t display_get_addressing_mode(display_t *self);
code_t display_reset(display_t *display, bool hard_reset);
code_t display_reinit(display_t *self, byte_t *init_args);

#endif