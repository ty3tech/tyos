#pragma once


#include "t3/ic/displays/core.h"
#include "t3/bin.h"



typedef struct {
    bin_writer_t writer;
    drawing_surface_t surface;
    uint8_t bytes_per_px;
    display_dim_t width;
    display_dim_t height;
    display_rotation_t rotation;
} frame_buf_t;


void frame_buf_init(frame_buf_t *self, display_dim_t width, display_dim_t height, color_mode_t color_mode, display_rotation_t rotation);
void frame_buf_set_rotation(frame_buf_t *self, display_rotation_t rotation);
