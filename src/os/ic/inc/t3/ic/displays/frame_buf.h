#pragma once


#include "t3/ic/displays/core.h"
#include "t3/ic/displays/display.h"
#include "t3/bin.h"
#include "t3/io/dma.h"



typedef struct {
    bin_writer_t writer;
    drawing_surface_t surface;
    uint8_t bytes_per_px;
    display_dim_t width;
    display_dim_t height;
    display_rotation_t rotation;
    dma_channel_t *dma;
} frame_buf_t;


void frame_buf_init(frame_buf_t *self, display_dim_t width, display_dim_t height, color_mode_t color_mode, display_rotation_t rotation);
void frame_buf_set_rotation(frame_buf_t *self, display_rotation_t rotation);
void frame_buf_set_dma(frame_buf_t *self, dma_channel_t *dma);
code_t frame_buf_write_to_display(frame_buf_t *self, display_t *display);