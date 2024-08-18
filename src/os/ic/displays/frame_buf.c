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
    // this driver natively supports resolutions up to 132x162
    // not all displays are this size, so offset indicates the difference
    // between the display size and driver size so that the screen
    // is always centered.

    // also, for some reason these commands take 16bit values even though the 
    // driver doesn't support dimensions over 8bit... so we could shift the
    // first byte >> 8 for good measure but, is should effectively always be 0.

    bin_writer_select(&self->writer, rect_width(&self->surface.rect), self->bytes_per_px, (databounds_t) {
        .xoffset = x0,
        .yoffset = y0,
        .width = width,
        .height = height,
        .bounds_behavior = DATABOUNDS_ERROR
    });

    // if (self->display_madctl.my) {
    //     // bottom to top
    //     if (self->display_madctl.mx) {
    //         // right to left
    //         __frame_buf_write_px(self, x0 + (x1 - x0), y0 + (y1 - y0), color);
    //     } else {
    //         // left to right

    //     }
    // } else {
    //     // top to bottom
    //     if (self->display_madctl.mx) {
    //         // right to left
    //         __frame_buf_write_px(self, x0 + (x1 - x0), y0 + (y1 - y0), color);
    //     } else {
    //         // left to right
            
    //     }
    // }
}

static code_t __frame_buf_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    frame_buf_t *self = surface->impl;
    if (x >= rect_width(&surface->rect) || y >= rect_height(&surface->rect)) {
        return CODE_OUT_OF_BOUNDS;
    }

    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
    __frame_buf_set_addr_win(self, x, y, x + 1, y + 1);
    bin_write(&self->writer, __px_buf, __buf_len);
    
    return CODE_SUCCESS;
}

static code_t __frame_buf_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    frame_buf_t *self = surface->impl;
    
    // TODO: account for scrolling here? if drawing off-canvas?
    if (w < 1 || h < 1) {
        return CODE_INVALID_SIZE;
    }

    if ((x >= rect_width(&surface->rect)) || (y >= rect_height(&surface->rect)))
        return CODE_OUT_OF_BOUNDS;
    if ((x + (w - 1)) >= rect_width(&surface->rect))  
        w = rect_width(&surface->rect) - x;
    if ((y + (h - 1)) >= rect_height(&surface->rect)) 
        h = rect_height(&surface->rect) - y;

    __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);

    __frame_buf_set_addr_win(self, x, y, w, h);

    bin_fill_selection(&self->writer, __px_buf, __buf_len);

    // if (__px_cnt > 1) {
    //     // some color modes (RGB444) split pixels across bytes, so half of the px is in one bytes,
    //     // and the other half is in the next meaning we need to make sure we aren't writing too many
    //     // pxs when writing this type of px data.
    //     // ex. odd-numbered lengths, fill_rect 23x17 would end up filling 24x18 if we don't stop 
    //     // writing the px data halfway through it
    //     // TODO: 
    // } else if (__px_cnt == 1) {
    //     // color modes with 1 px per payload can simply write the number of times requested
    //     // by the drawing shape/area
    //     for (y = h; y > 0; y--) {
    //         for (x = w; x > 0; x--) {
    //             bin_write(&self->writer, __px_buf, __buf_len);
    //         }
    //     }
    // } else {
    //     return error(CODE_ERROR, "failed to get color bytes for color %u in color_mode %u", color.color32, surface->color_mode);
    // }

    return CODE_SUCCESS;
}


void frame_buf_init(frame_buf_t *self, display_dim_t width, display_dim_t height, color_mode_t color_mode, display_rotation_t rotation) {
    self->width = width;
    self->height = height;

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
