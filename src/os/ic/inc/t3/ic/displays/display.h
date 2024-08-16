// https://github.com/olikraus/Ucglib_Arduino/tree/master

#pragma once


#include "t3/core.h"
#include "t3/stream.h"
#include "t3/gui/canvas.h"


typedef uint16_t display_dim_t;


typedef struct {
    display_dim_t x;
    display_dim_t y;
} px_t;

typedef enum {
    DISPLAY_ROTATION_0,
    DISPLAY_ROTATION_90,
    DISPLAY_ROTATION_180,
    DISPLAY_ROTATION_270,
} display_rotation_t;

typedef struct {
    drawing_surface_t surface;
    display_dim_t width;
    display_dim_t height;
    bytes_t buf;
} frame_buffer_t;

typedef struct __display {
    drawing_surface_t surface;
    drawing_surface_t *buf;
    stream_t *io;
    display_dim_t width;
    display_dim_t height;
    bitdepth_t bitdepth;
    color_modes_t supported_color_modes;
    color_mode_t color_mode;
    code_t (*write_cmd)(struct __display *display, void *cmd, len_t len);
    code_t (*write_data)(struct __display *display, void *data, len_t len);
    bool (*can_scroll)(struct __display *display);
    bool (*can_rotate)(struct __display *display);
    code_t (*set_rotation)(struct __display *display, display_rotation_t rot);
    impl_t impl;
} display_t;



void display_init(display_t *self, impl_t impl, display_dim_t width, display_dim_t height, 
    color_modes_t supported_color_modes, color_mode_t default_color_mode,
    surface_draw_px_t draw_px, surface_fill_rect_t fill_rect);
drawing_surface_t *display_get_surface(display_t *self);
drawing_surface_t *display_create_buf(display_t *self);
code_t display_set_color_mode(color_mode_t color_mode);
