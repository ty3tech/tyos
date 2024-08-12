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

typedef struct {
    drawing_surface_t surface;
    drawing_surface_t *buf;
    stream_t *io;
    display_dim_t width;
    display_dim_t height;
    code_t (*write_cmd)(display_t *self, byte_t *cmd, len_t len);
    code_t (*write_data)(display_t *self, byte_t *data, len_t len);
    bool (*can_scroll)(display_t *self);
    bool (*can_rotate)(display_t *self);
    code_t (*set_rotation)(display_t *self, display_rotation_t rot);
    impl_t impl;
} display_t;



void display_init(display_t *self, impl_t impl, display_dim_t width, display_dim_t height,
    void (*draw_px)(struct __drawing_surface *self, pt1_t x, pt1_t y, color_t color),
    void (*fill_rect)(struct __drawing_surface *self, pt2_t top_left, pt2_t bottom_right, color_t color));
drawing_surface_t *display_get_surface(display_t *self);
drawing_surface_t *display_create_buf(display_t *self);
