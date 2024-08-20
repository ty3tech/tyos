#include "t3/ic/displays/frame_buf.h"


static byte_t __px_buf[4] = {0,0,0,0};
static len_t __buf_len;
static len_t __px_cnt;
static len_t __bits_per_px;

static void __frame_buf_write_px(frame_buf_t *self, pt1_t x, pt1_t y, color_t color) {
    drawing_surface_t *surface = &self->surface;
    surface->draw_px(surface, x, y, color);

}

void __frame_buf_set_addr_win(frame_buf_t *self, pt1_t x0, pt1_t y0, pt1_t width, pt1_t height) {
    bin_writer_select(&self->writer, rect_width(&self->surface.rect), self->bytes_per_px, (databounds_t) {
        .xoffset = x0,
        .yoffset = y0,
        .width = width,
        .height = height,
        .bounds_behavior = DATABOUNDS_ERROR
    });
}

static code_t __frame_buf_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    frame_buf_t *self = surface->impl;
    if (x >= rect_width(&surface->rect) || y >= rect_height(&surface->rect) ||
        x < 0 || y < 0) {
        return CODE_OUT_OF_BOUNDS;
    }

    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
    __frame_buf_set_addr_win(self, x, y, 1, 1);
    bin_fill_selection(&self->writer, __px_buf, __buf_len);
    
    return CODE_SUCCESS;
}

static code_t __frame_buf_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    frame_buf_t *self = surface->impl;
    
    // TODO: account for scrolling here? if drawing off-canvas?

    if ((x >= rect_width(&surface->rect)) || (y >= rect_height(&surface->rect))) {
        // if rect starts off canvas, then the entire thing will be off screen
        return CODE_OUT_OF_BOUNDS;
    }

    // if rect is partially visible, crop it to only the visible rectangle
    if ((x + (w - 1)) >= rect_width(&surface->rect)) {
        w = rect_width(&surface->rect) - x;
    } else if (x < 0) {
        w += x;
        x = 0;
    }
    if ((y + (h - 1)) >= rect_height(&surface->rect)) {
        h = rect_height(&surface->rect) - y;
    } else if (y < 0) {
        h += y;
        y = 0;
    }

    // if  rect has no dimension after adjustments, then ignore it
    if (w < 1 || h < 1) {
        return CODE_INVALID_SIZE;
    }

    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);

    __frame_buf_set_addr_win(self, x, y, w, h);

    bin_fill_selection(&self->writer, __px_buf, __buf_len);

    return CODE_SUCCESS;
}


void frame_buf_init(frame_buf_t *self, display_dim_t width, display_dim_t height, color_mode_t color_mode, display_rotation_t rotation) {
    self->width = width;
    self->height = height;
    self->dma = NULL;

    bitdepth_t depth = color_mode_bit_depth(color_mode);
    divmodu32_result_t divmod = divmodu32(depth, 8);
    self->bytes_per_px = divmod.quotient + (divmod.remainder ? 1 : 0);
    len_t __buf_len = self->bytes_per_px * width * height;

    bin_writer_init(&self->writer, bytes_alloc(__buf_len), __buf_len, DATABOUNDS_ERROR);
    
    drawing_surface_init(&self->surface, rect2(0, 0, width, height), color_mode,
        __frame_buf_draw_px, __frame_buf_fill_rect);
    // TODO: should impl be requried to pass in?
    self->surface.impl = self;

    frame_buf_set_rotation(self, rotation);
}


void frame_buf_set_rotation(frame_buf_t *self, display_rotation_t rotation) {
    self->rotation = rotation;
    if (self->rotation == DISPLAY_ROTATION_90 || self->rotation == DISPLAY_ROTATION_270) {
        self->surface.rect = rect2(0, 0, self->height, self->width);
    } else {
        self->surface.rect = rect2(0, 0, self->width, self->height);
    }
}

void frame_buf_set_dma(frame_buf_t *self, dma_channel_t *dma) {
    if (self->dma != NULL) {
        // TODO: release previous dma channel
    }
    self->dma = dma;
}

code_t frame_buf_write_to_display(frame_buf_t *self, display_t *display) {
    code_t result = display->set_addr_win(display, 
        self->surface.rect.tl.x, 
        self->surface.rect.tl.y, 
        rect_width(&self->surface.rect), 
        rect_height(&self->surface.rect));
    
    if (SUCCESS) {
        // enable data mode
        display_bus_write_data(&display->bus, NULL, 0);
        
        if (self->dma != NULL) {
            result = dma_ch_start(self->dma);
        } else {
            result = display_bus_write_data(&display->bus, self->writer.data->buf, self->writer.data->size);
        }
    }

    return result;
}
