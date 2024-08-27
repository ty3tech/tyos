// goldmine of c display drivers
// https://github.com/olikraus/u8g2/tree/master/csrc

// https://github.com/olikraus/Ucglib_Arduino/tree/master

#pragma once


#include "t3/ic/displays/core.h"
#include "t3/stream.h"
#include "t3/time.h"
#include "t3/ic/displays/display_bus.h"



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
    display_dim_t width;
    display_dim_t height;
    display_rotation_t rotation;
    bitdepth_t bitdepth;
    // color_modes_t supported_color_modes;
    // color_mode_t color_mode;
    display_window_t win;
    // display_madctl_t madctl;
    // TODO: should write_cmd/data be interface functions? how will base display class ever know how to use them?
    // same with io probably since that's tied to these
    // code_t (*write_cmd)(struct __display *display, void *cmd, len_t len);
    // code_t (*write_data)(struct __display *display, void *data, len_t len);
    code_t (*set_addr_win)(struct __display *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h);
    code_t (*create_frame_buf)(struct __frame_buf *frame_buf, struct __display *display);
    code_t (*reset)(struct __display *self);
    display_caps_t can_scroll;
    display_caps_t can_rotate;
    display_caps_t can_set_backlight;
    code_t (*set_rotation)(struct __display *display, display_rotation_t rot);
    code_t (*set_backlight)(struct __display *display, float brightness);
    // void (*draw_frame)(struct __display *display, frame_buf_t *frame);
    impl_t impl;
    display_state_t *state;
} display_t;

typedef struct {
    // display_driver_t *driver;
    void *display_impl;
    // display_bus_interface_t bus_interface;
    // void *bus_impl;
    // io_pin_t **bus_pins;
    size2_t *resolution;
    code_t (*set_rotation)(struct __display *display, display_rotation_t rot);
    code_t (*set_backlight)(struct __display *display, float brightness);
    code_t (*create_frame_buf)(struct __frame_buf *frame_buf, struct __display *display);
    code_t (*dispose)(struct __display *display);
    display_bus_init_params_t bus_params;
} display_init_params_t;

void display_init_i2c(display_t *self, display_driver_t *driver, 
    i2c_dev_t *i2c_dev, io_pin_t *rst, display_init_params_t *params);

void display_init_spi4(display_t *self, display_driver_t *driver, 
    spi_t *spi, io_pin_t *dc, io_pin_t *rst, display_init_params_t *params);

void display_init(display_t *self, display_driver_t *driver, display_init_params_t *params);
// void display_init2(display_t *self, impl_t impl, display_dim_t width, display_dim_t height, 
//     color_modes_t supported_color_modes, color_mode_t default_color_mode,
//     display_bus_interface_t bus_interface, void *bus_impl, uint32_t max_speed_hz, io_pin_t *dc, io_pin_t *rst,
//     code_t (*set_addr_win)(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h),
//     code_t (*create_frame_buf)(struct __frame_buf *frame_buf, struct __display *display));
// drawing_surface_t *display_get_surface(display_t *self);
drawing_surface_t *display_create_buf(display_t *self);
code_t display_set_color_mode(color_mode_t color_mode);
// display_madctl_t display_madctl(bool my, bool mx,  bool mv, bool ml, bool rgb, bool mh);
code_t display_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color);
code_t display_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
// code_t display_set_addr_win(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h);
// code_t display_reset(display_t *self);
