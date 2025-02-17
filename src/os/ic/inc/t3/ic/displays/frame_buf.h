#pragma once


#include "t3/ic/displays/core.h"
#include "t3/core/bin.h"
#include "t3/io/dma.h"


#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)


typedef struct __frame_buf {
    bin_writer_t writer;
    drawing_surface_t surface;
    struct __display *display;
    int16_t bytes_per_px;
    display_dim_t width;
    display_dim_t height;
    display_rotation_t rotation;
#if OS_CAPS_AND(IO_DMA, IO_IRQ)
    dma_channel_t *dma;
    bool auto_update_dma;
    bool is_dma_writing;
#endif
} frame_buf_t;


code_t frame_buf_from_display(frame_buf_t *self, struct __display *display);
code_t frame_buf_init(frame_buf_t *self, display_dim_t width, display_dim_t height, color_mode_t color_mode, display_rotation_t rotation);
void frame_buf_set_rotation(frame_buf_t *self, display_rotation_t rotation);
code_t frame_buf_write_to_display(frame_buf_t *self, struct __display *display);
#if OS_CAPS_AND(IO_DMA, IO_IRQ)
code_t frame_buf_create_dma(frame_buf_t *self, bool auto_update);
void frame_buf_set_dma(frame_buf_t *self, dma_channel_t *dma, bool auto_update);
#endif

#endif