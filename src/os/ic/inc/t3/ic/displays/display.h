// https://github.com/olikraus/Ucglib_Arduino/tree/master

#pragma once


#include "t3/core.h"
#include "t3/stream.h"
#include "t3/gui/canvas.h"

struct __display;

typedef uint16_t display_dim_t;

typedef bool (*display_caps_t)(struct __display *display);

extern const display_caps_t display_caps_true;
extern const display_caps_t display_caps_false;

typedef struct {
    display_dim_t x;
    display_dim_t y;
} px_t;

typedef enum {
    DISPLAY_ROTATION_0 = 0,
    DISPLAY_ROTATION_90 = 90,
    DISPLAY_ROTATION_180 = 180,
    DISPLAY_ROTATION_270 = 270,
    DISPLAY_ROTATION_360 = 0,
} display_rotation_t;

typedef struct {
    drawing_surface_t surface;
    display_dim_t width;
    display_dim_t height;
    bytes_t buf;
} frame_buffer_t;

typedef struct {
    pt1_t colstart;
    pt1_t rowstart;
    display_rotation_t rotation;
    pt1_t xstart;
    pt1_t ystart;
} display_window_t;


typedef struct __display {
    drawing_surface_t surface;
    drawing_surface_t *buf;
    stream_t *io;
    display_dim_t width;
    display_dim_t height;
    bitdepth_t bitdepth;
    color_modes_t supported_color_modes;
    color_mode_t color_mode;
    display_window_t win;
    // TODO: should write_cmd/data be interface functions? how will base display class ever know how to use them?
    // same with io probably since that's tied to these
    code_t (*write_cmd)(struct __display *display, void *cmd, len_t len);
    code_t (*write_data)(struct __display *display, void *data, len_t len);
    display_caps_t can_scroll;
    display_caps_t can_rotate;
    display_caps_t can_set_backlight;
    code_t (*set_rotation)(struct __display *display, display_rotation_t rot);
    code_t (*set_backlight)(struct __display *display, float brightness);
    impl_t impl;
} display_t;



void display_init(display_t *self, impl_t impl, display_dim_t width, display_dim_t height, 
    color_modes_t supported_color_modes, color_mode_t default_color_mode,
    surface_draw_px_t draw_px, surface_fill_rect_t fill_rect);
drawing_surface_t *display_get_surface(display_t *self);
drawing_surface_t *display_create_buf(display_t *self);
code_t display_set_color_mode(color_mode_t color_mode);
