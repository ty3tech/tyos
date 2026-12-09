#include "t3/ic/displays/frame_buf.h"
#include "t3/ic/displays/display.h"
#include "t3/core/log.h"
#include "t3/gui/color.h"


#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)

#define __buf_len (CFG_GUI_COLOR_MAX_BITDEPTH / BITS_PER_BYTE) // this is the maximum size of a color_t in bytes, i.e. 4 bytes for RGB888
static byte_t __px_buf[__buf_len] = {0}; // should this be sizeof(color_t) as well?
static len_t __px_cnt;
static len_t __total_px;
static pt1_t __px_offset;


static code_t __frame_buf_swap_buffers(frame_buf_t *self);
static code_t __frame_buf_lock(frame_buf_t *self, sindex_t index);
static code_t __frame_buf_unlock(frame_buf_t *self, sindex_t index);
static code_t __verify_dma_ready_to_start(frame_buf_t *self);


#define __INCREMENT0(_n, _max) _n, __INCREMENT(_n + 1, _max)

#define __INCREMENT(_n, _max) _n, __INCREMENT ## _n(_n + 1, _max)
#define INCREMENT(_n) __INCREMENT(0, _max)

#define __BUF_COUNT(_out_count) \
    _out_count = 0; \
    for (int i = 0; i < CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS; i++) { \
        if (self->buffers[i] != NULL) { \
            _out_count++; \
        } else { break; } \
    }

static bool __buf_index_is_invalid(frame_buf_t *self, sindex_t index) {
    return (index < 0 || index >= CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS || self->buffers[index] == NULL);
}

static bool __buf_index_is_valid(frame_buf_t *self, sindex_t index) {
    return !__buf_index_is_invalid(self, index);
}

static sindex_t __frame_buf_current_index(frame_buf_t *self, ibuf_t *buf) {
    for (int i = 0; i < CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS; i++) {
        if (buf == self->buffers[i]) {
            return i;
        }
    }
    return INDEX_INVALID; // should never happen, but just in case
}

static sindex_t __frame_buf_current_write_index(frame_buf_t *self) {
    return __frame_buf_current_index(self, self->write_buffer);
}

static sindex_t __frame_buf_current_read_index(frame_buf_t *self) {
    return __frame_buf_current_index(self, self->read_buffer);
}

static sindex_t __frame_buf_next_index(frame_buf_t *self, ibuf_t *buf) {
    sindex_t ix_cur = __frame_buf_current_index(self, buf);
    sindex_t ix_next = ix_cur + 1;
    if (ix_next >= CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS || self->buffers[ix_next] == NULL) {
        ix_next = 0;
    }
    if (self->buffers[ix_next] == NULL) {
        // should never happen unless we are misconfigured with no buffers, but just in case
        return INDEX_INVALID;
    }
    return ix_next;
}

static sindex_t __frame_buf_next_write_index(frame_buf_t *self) {
    return __frame_buf_next_index(self, self->write_buffer);
}

static sindex_t __frame_buf_next_read_index(frame_buf_t *self) {
    return __frame_buf_next_index(self, self->read_buffer);
}

uint8_t frame_buf_buffer_count(frame_buf_t *self) {
    uint8_t count = 0;
    for (int i = 0; i < CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS; i++) {
        if (self->buffers[i] != NULL) {
            count++;
        } else {
            break;
        }
    }
    return count;
}

static sindex_t __frame_buf_dma_index(frame_buf_t *self) {
    if (self->dma == NULL) {
        return INDEX_INVALID; // no DMA, so we are not using it
    }
    if (self->dma->src.impl == self->buffers[0]->buf) {
        return 0;
    } else if (self->dma->src.impl == self->buffers[1]->buf) {
        return 1;
    } else {
        return INDEX_INVALID; // should never happen, but just in case
    }
}

void __frame_buf_set_addr_win(frame_buf_t *self, pt1_t x0, pt1_t y0, pt1_t width, pt1_t height) {
    size2_t win_rect = drawing_surface_get_dimensions(&self->surface, true);

    if (self->bytes_per_px < 0) {
        // TODO: this assumes ram is storead in "COL/PAGE" order, where there is a column per 
        // horizontal px, and a pager per 8 vertical px. This is the case for most displays
        // but maybe not all? if not, this will need to be adjusted and a parameter will
        // need to be set to indicate the order of bits, i.e. COL_PAGE vs ROW_PAGE
        bin_writer_select(&self->writer, win_rect.width, 1, self->buffer_offset, (databounds_t) {
            .xoffset = x0,
            .yoffset = y0 / (-self->bytes_per_px),
            .width = width,
            .height = height / (-self->bytes_per_px),
            .bounds_behavior = DATABOUNDS_ERROR,
        });
        bin_reader_select(&self->reader, win_rect.width, 1, self->buffer_offset, (databounds_t) {
            .xoffset = x0,
            .yoffset = y0 / (-self->bytes_per_px),
            .width = width,
            .height = height / (-self->bytes_per_px),
            .bounds_behavior = DATABOUNDS_ERROR,
        });
    } else {
        bin_writer_select(&self->writer, win_rect.width, self->bytes_per_px, self->buffer_offset, (databounds_t) {
            .xoffset = x0,
            .yoffset = y0,
            .width = width,
            .height = height,
            .bounds_behavior = DATABOUNDS_ERROR
        });
        bin_reader_select(&self->reader, win_rect.width, self->bytes_per_px, self->buffer_offset, (databounds_t) {
            .xoffset = x0,
            .yoffset = y0,
            .width = width,
            .height = height,
            .bounds_behavior = DATABOUNDS_ERROR
        });
    }
    // self->reader.selection = self->writer.selection;
    // self->reader.pos = 0;
}


static code_t __frame_buf_begin_write(frame_buf_t *self, uint8_t buf_index) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(__buf_index_is_valid(self, buf_index), CODE_INDEX_OUT_OF_RANGE);
    
    // we lock the write buffer because it is about to become the read buffer (or if we are single
    // buffered, they will be the same)
    code_t result = __frame_buf_lock(self, __frame_buf_current_write_index(self));

    if (result == CODE_RESOURCE_UNAVAILABLE || self->is_writing) {
        // is_write_pending indicates that when the frame buffer is unlocked, it should immediately
        // begin another write to the display
        self->is_write_pending = true;
        return CODE_IN_PROGRESS;
    } else if (FAILURE) {
        return error(result, "frame_buf_write_to_display: unable to lock frame buffer");
    }
    
    if (!self->is_locked[buf_index]) {
        return error(CODE_INVALID_ACTION, "frame_buf_write_to_display: frame buffer[%i] is not locked", buf_index);
    }
    
    self->is_write_pending = false;

    slen_t buf_count;
    __BUF_COUNT(buf_count);
    
    if (buf_count > 1) {
        try_fail(__frame_buf_swap_buffers(self));
    }

    return CODE_SUCCESS;
}


static code_t __frame_buf_write_to_dbus(frame_buf_t *self, display_bus_t *dbus, void *buf, len_t buf_len) {
#if OS_CAPS(IO_DMA)
    if (self->dma != NULL) {
        // enable data mode
        if_not_try(__verify_dma_ready_to_start(self)) {
            __frame_buf_unlock(self, __frame_buf_current_read_index(self));
            return error(_os_code, "__frame_buf_write_to_display_area: DMA channel not ready to start");
        }
        self->is_writing = true;
        display_bus_set_mode(dbus, DBUS_MODE_DATA);
        if_not_try(dma_ch_start(self->dma)) {
            __frame_buf_unlock(self, __frame_buf_current_read_index(self));
            return error(_os_code, "__frame_buf_write_to_display_area: failed to start DMA channel");
        }
        // to indicate to the caller that the draw op is asynchronous
        return CODE_IN_PROGRESS;
    } else {
#endif
        self->is_writing = true;
        code_t result = display_bus_write_data(dbus, buf, buf_len);
        self->is_writing = false;

        try(__frame_buf_unlock(self, __frame_buf_current_read_index(self)));
        
        if (FAILURE) {
            return error(result, "__frame_buf_write_to_display_area: failed to write to display bus");
        } else {
#if OS_CAPS(CORE_EVENTS)
            event_emit(&self->write_complete, self, NULL);
#endif
            return drawing_surface_async_draw_completed(&self->surface);
        }
    }
}

code_t frame_buf_write_to_dbus(frame_buf_t *self, display_bus_t *dbus) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(dbus != NULL, CODE_NULL_REF);

    try_fail(__frame_buf_begin_write(self, __frame_buf_current_write_index(self)));

    return __frame_buf_write_to_dbus(self, dbus, self->writer.data->buf, self->writer.data->size);
}

static code_t __frame_buf_write_to_display_area(frame_buf_t *self, display_t *display, uint8_t buf_index, rect2_t *area, void *buf, len_t buf_len) {
    validatec(display != NULL, CODE_NULL_REF);
    validatec(buf != NULL, CODE_NULL_REF);
    
    try_fail(__frame_buf_begin_write(self, buf_index));

    if (area == NULL) {
        rect2_t win_rect = drawing_surface_get_rect(&self->surface, true);
        area = &win_rect;
    }
    
    // __frame_buf_begin_write has locked the buffer. if the window can't be set nothing
    // is going to be sent, so nothing would ever unlock it again.
    //
    // called without try(): that macro logs every failure, and CODE_NOT_CONNECTED is
    // not one to log. it means the display is unplugged (display_is_connected), and it
    // comes back on every frame until the display has returned. this call has to keep
    // being made while it is gone: it is also what looks for the display.
    code_t win_result = display->set_addr_win(display, area->tl.x, area->tl.y,
        rect2_width(area), rect2_height(area));

    if (IS_FAILURE(win_result)) {
        __frame_buf_unlock(self, __frame_buf_current_read_index(self));
        if (win_result == CODE_NOT_CONNECTED) {
            return win_result;
        }
        return error(win_result, "frame_buf: failed to set the display window, frame not sent");
    }

    return __frame_buf_write_to_dbus(self, &display->bus, buf, buf_len);
}

code_t frame_buf_write_to_display(frame_buf_t *self, display_t *display) {
    validatec(self != NULL, CODE_NULL_REF);

    if (display == NULL) {
        // if no display is provided, we will try to write to the display associated with the frame buffer's surface
        display = self->display;
    }
    
    validatec(display != NULL, CODE_NULL_REF);

    rect2_t rect = drawing_surface_get_rect(&self->surface, true);
    return __frame_buf_write_to_display_area(self, display, __frame_buf_current_write_index(self), &rect, self->writer.data->buf, self->writer.data->size);
}

code_t frame_buf_write_to_surface(frame_buf_t *self, drawing_surface_t *surface) {
    validatec(self != NULL, CODE_NULL_REF);

    if (surface == NULL) {
        // if no surface is provided, we will try to write to the surface associated with the frame buffer
        surface = &self->surface;
    }
    
    validatec(surface != NULL, CODE_NULL_REF);
    validatecs(surface->draw != NULL || surface->draw_px != NULL || surface->draw_px_alpha != NULL, CODE_NULL_REF, "drawing surface must implement at least draw, draw_px, or draw_px_alpha");
    
    // handle any special cases for certain surface types
    if (surface->surface_type == DRAWING_SURFACE_TYPE_DISPLAY) {
        display_t *display = surface->impl;
        validatec(display != NULL, CODE_NULL_REF);
        return frame_buf_write_to_display(self, display);
    } else {
        // generic drawing surface draw call
        rect2_t fb_area = drawing_surface_get_rect(&self->surface, true);

        return surface->draw(surface, &fb_area, self->writer.data->buf);
    }
}

code_t frame_buf_write(frame_buf_t *self) {
    if (self->display != NULL) {
        return frame_buf_write_to_display(self, self->display);
    } else {
        return error(CODE_INVALID_STATE, "frame_buf_write: no display or surface to write to");
    }
}


// ---- 1-bit buffers ----
//
// The buffer of a 1-bit frame_buf has the layout of the display RAM of the SSD1306
// family (SSD1306, SSD1309, SH1106), so that it can be sent to the display as it is:
//
//  - one byte is 8 pixels on top of each other in one column. bit 0 is the top one.
//  - 8 rows of pixels are a "page". a 128x64 display has 8 pages of 128 bytes.
//
// So the bit of a pixel is always y % 8, and its page is y / 8. The addressing mode
// does not change that. It is the order in which the display takes the bytes, which
// makes it the order they have in the buffer:
//
//  - DISPLAY_ADDRESSING_MODE_HORIZONTAL: page after page, each one left to right.
//        index = page * width + x
//  - DISPLAY_ADDRESSING_MODE_VERTICAL: column after column, each one top to bottom.
//        index = x * (height / 8) + page
//
// Returns the index of the byte (not counting buffer_offset), or -1 when the
// addressing mode is not supported (page mode: TODO).
static sindex_t __frame_buf_mono_index(frame_buf_t *self, pt1_t x, pt1_t page) {
    if (self->addressing_mode == DISPLAY_ADDRESSING_MODE_HORIZONTAL) {
        return (page * self->width) + x;
    } else if (self->addressing_mode == DISPLAY_ADDRESSING_MODE_VERTICAL) {
        return (x * (self->height / 8)) + page;
    }
    return -1;
}

static code_t __frame_buf_draw_px_alpha(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color, uint8_t alpha) {
    if (alpha == 0) {
        return CODE_SUCCESS;
    }
    if (x < 0 || x >= rect2_width(&surface->rect) || y < 0 || y >= rect2_height(&surface->rect) ) {
        return CODE_UNHANDLED;
    }

    frame_buf_t *self = surface->impl;

    slen_t bitdepth = (slen_t)color_mode_bitdepth(surface->color_mode);

    if (bitdepth == 1) {
        // see "1-bit buffers" above for the layout
        sindex_t buf_index = __frame_buf_mono_index(self, x, y / 8);

        if (buf_index < 0) {
            return error(CODE_UNSUPPORTED, "frame_buf: unsupported addressing mode %u", self->addressing_mode);
        }

        byte_t *px_data = (byte_t*)self->writer.data->buf + self->buffer_offset + buf_index;

        if (color_meets_mono_threshold(color)) {
            *px_data |= (0x01 << (y % 8));
        } else {
            *px_data &= ~(0x01 << (y % 8));
        }
    } else if (bitdepth < 8) {
        // TODO: COLOR_MODE_GRAY111
    } else {
        if (bitdepth % 8 > 0) {
            // TODO: COLOR_MODE_RGB444, etc.
        } else {
            __frame_buf_set_addr_win(self, x, y, 1, 1);
            
            // good ol fashioned 8-bit-based color
            slen_t bytes_per_px = bitdepth / 8;

            len_t px_len;
            if (surface->alpha_compositing_op != ALPHA_COMPOSITING_NONE && alpha > 0 && alpha < 255) {
                byte_t bytes_read[__buf_len];
                color_t px_read = 0;
                if (bin_read_selection(&self->reader, 0, sizeof(color_t), bytes_read) < __buf_len) {
                    error(CODE_ERROR, "frame_buf: unable to read from frame buffer");
                }

                for (int i = 0; i < __buf_len; i++) {
                    px_read |= (bytes_read[i] << (((__buf_len - 1) - i) * 8));
                }

                color_channels_t read_ch;
                color_channels_t write_ch;
                color_get_channels(&px_read, surface->color_mode, &read_ch);
                color_get_channels(&color, surface->color_mode, &write_ch);
                write_ch.a = alpha;
                color_channels_t blended_ch;
                color_channels_composite(&read_ch, &write_ch, ALPHA_MODE_NONE, ALPHA_MODE_STRAIGHT, ALPHA_COMPOSITING_OVER, &blended_ch);
                color_t blended_color = color_channels_convert(&blended_ch, surface->color_mode, &color);
                px_len = color_get_bytes(&blended_color, surface->color_mode, &__px_cnt, &bitdepth, __px_buf);
            } else {
                px_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &bitdepth, __px_buf);
            }

            if (px_len != bytes_per_px) {
                return error(CODE_ERROR, "frame_buf: unable to pack color bytes. pack_len=%u, __buf_len=%u", px_len, bytes_per_px);
            }

            bin_fill_selection(&self->writer, __px_buf, bytes_per_px);
        }
    }
    
    return CODE_SUCCESS;
}

static code_t __frame_buf_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    return __frame_buf_draw_px_alpha(surface, x, y, color, 255);
}

static code_t __frame_buf_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    frame_buf_t *self = surface->impl;

    bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);
    slen_t bytes_per_px = bitdepth / 8;
    __total_px = w * h;
    __px_offset = 0;
    
    if (bitdepth == 0) {
        return CODE_INVALID_ARGS;
    }
    
    if (bitdepth == 1) {
        // the pixels start buffer_offset bytes into the buffer (the SSD1306 keeps its I2C
        // control byte in front of them), so that many bytes of it are not pixels
        if ((__total_px / 8) == self->writer.data->size - self->buffer_offset) {
            // fill the entire frame buffer with the color
            if (color_meets_mono_threshold(color)) {
                memset(self->writer.data->buf + self->buffer_offset, 0xff, self->writer.data->size - self->buffer_offset);
            } else {
                memset(self->writer.data->buf + self->buffer_offset, 0x00, self->writer.data->size - self->buffer_offset);
            }
            return CODE_SUCCESS;
        }
        
        // see "1-bit buffers" above for the layout. clip to the buffer first: the
        // loops below write whole bytes without checking again.
        pt1_t x_end = x + w;
        pt1_t y_end = y + h;

        if (x < 0) { x = 0; }
        if (y < 0) { y = 0; }
        if (x_end > (pt1_t)self->width) { x_end = self->width; }
        if (y_end > (pt1_t)self->height) { y_end = self->height; }

        if (x >= x_end || y >= y_end) {
            return CODE_SUCCESS;
        }
        if (__frame_buf_mono_index(self, 0, 0) < 0) {
            return error(CODE_UNSUPPORTED, "frame_buf: unsupported addressing mode %u", self->addressing_mode);
        }

        bool is_color = color_meets_mono_threshold(color);
        byte_t *px_buf = (byte_t*)self->writer.data->buf + self->buffer_offset;
        pt1_t page_start = y / 8;
        pt1_t page_end = (y_end - 1) / 8;

        for (pt1_t page = page_start; page <= page_end; page++) {
            // the bits of this page that are inside the rect. only the first and the
            // last page can be partial.
            pt1_t bit_start = page == page_start ? (y % 8) : 0;
            pt1_t bit_end = page == page_end ? ((y_end - 1) % 8) : 7;
            byte_t mask = (byte_t)((0xff << bit_start) & (0xff >> (7 - bit_end)));

            for (pt1_t bx = x; bx < x_end; bx++) {
                // blend into what the buffer already has in this byte
                if (is_color) {
                    px_buf[__frame_buf_mono_index(self, bx, page)] |= mask;
                } else {
                    px_buf[__frame_buf_mono_index(self, bx, page)] &= ~mask;
                }
            }
        }
    } else if (bitdepth < 8) {
        // TODO: COLOR_MODE_GRAY111
        // the below code was a first attempt at generic bitmask coloring
        // it did not work for 1-bit color, and may not work for others
        // leaving in place for a reference


        // memset(__px_buf, 0, 4);
        // byte_t first_px, last_px;
        // int16_t buf_start_index = -1, buf_end_index = -1;

        // // see if we're starting offset from the beginning of a byte
        // pt1_t px_start = y % 8; // 8 px per 'row' (page)
        // if (px_start > 0) {
        //     // if we're starting offset from the beginning of a byte, fill the offset bits
        //     // with their current values from the frame buffer
        //     buf_start_index = ((y / 8) * self->width) + x;
        //     for (uint16_t i = 0; i < px_start; i++) {
        //         __px_buf[0] |= ((self->writer.data->buf[buf_start_index] >> i) & 0x01);
        //     }

        //     __buf_len = color_pack_bytes(&color, surface->color_mode, 8, px_start, &__px_offset, __px_buf);
        //     // __total_px -= px_start;
        //     first_px = __px_buf[0];
        //     // self->writer.data->buf[buf_start_index] = __px_buf[0];
        // } else {
        //     first_px = color.color32 > 0 ? 0xff : 0x00;
        // }
        
        // // __buf_len = color_pack_bytes(&color, surface->color_mode, __total_px, 0, &__px_offset, __px_buf);

        // // see if we're ending offset from the end of a byte
        // pt1_t px_end = __total_px % 8; // 8 px per 'row' (page)
        // if (px_end % 8 > 0) {
        //     __px_offset = __total_px - px_end;
        //     __buf_len = color_pack_bytes(&color, surface->color_mode, __total_px, 0, &__px_offset, __px_buf);

        //     // last px is not a full byte, pad it and re-write
        //     buf_end_index = (((y + h) / 8) * self->width) + (x + w);
        //     for (uint16_t i = px_end; i < 8; i++) {
        //         __px_buf[__buf_len - 1] |= ((self->writer.data->buf[buf_end_index] >> i) & 0x01);
        //     }
        //     last_px = __px_buf[__buf_len - 1];
        // } else {
        //     last_px = color.color32 > 0 ? 0xff : 0x00;
        // }
        
        // // fill the entire selection with the color
        // color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
        // bin_fill_selection(&self->writer, __px_buf, 1);

        // // then re-color the first and last px to blend with the existing color
        // if (buf_start_index >= 0) {
        //     self->writer.data->buf[buf_start_index] = first_px;
        // }
        // if (buf_end_index >= 0) {
        //     self->writer.data->buf[buf_end_index] = last_px;
        // }
    } else {
        __frame_buf_set_addr_win(self, x, y, w, h);

        if (bitdepth % 8 > 0) {
            // pixels do not fit evenly into bytes. they must be packed across multiple,
            // or the last byte must be padded with zeros
            // TODO: COLOR_MODE_RGB444
        } else {
            // pixels fit evenly into bytes
            // no need to re-write the last byte(s)
            len_t pack_len = color_pack_bytes(&color, surface->color_mode, __total_px, 0, &__px_offset, __px_buf);
            if (pack_len != bytes_per_px) {
                return error(CODE_ERROR, "frame_buf: unable to pack color bytes. pack_len=%u, __buf_len=%u", pack_len, bytes_per_px);
            }
            try_fail(bin_fill_selection(&self->writer, __px_buf, bytes_per_px));
        }
    }

    return CODE_SUCCESS;
}

// TODO: this is probably an inefficient way to use the frame_buf, but needs to be
// implemented to support the surface interface. ideally canvas draws or some other higher level
// component would be making draw calls rather than calling surface methods directly, but needs
// to be supported regardless
static code_t __frame_buf_surface_draw(drawing_surface_t *surface, rect2_t *area, byte_t *px_map) {
    validatec(surface != NULL && area != NULL && px_map != NULL, CODE_NULL_REF);

    // TODO: this needs testing, this is all theoretical implementation
    frame_buf_t *self = surface->impl;
    validatec(self != NULL, CODE_NULL_REF);
    validatecs(&self->surface == surface, CODE_INVALID_STATE, "__frame_buf_surface_draw: surface does not match the frame_buf->surface");

    dim_t w = rect2_width(area);
    dim_t xend = area->tl.x + w;
    dim_t h = rect2_height(area);
    dim_t yend = area->br.y + h;
    uint8_t bpp = color_mode_bytes_per_px(surface->color_mode);

    code_t result = CODE_NO_CHANGE;
    // TODO: this assumes we are drawing in 'row mode' (left to right, then top to bottom)
    // which needs to be tested to ensure it aligns with display modes, etc. 
    // we can make the rule that frame_buf always draws this way, then determines how to
    // send it's buffer to the display based on display config or whatever, but
    // not sure right now that all the assumptions on drawing are the same...
    for (dim_t y = area->tl.y; y < yend; y++) {
        for (dim_t x = area->tl.x; x < xend; x++) {
            result = __frame_buf_draw_px(surface, x, y, px_map[((y * w) + x) * bpp]);

            if (result != CODE_SUCCESS) {
                try(result);
                break;
            }
        }
    }
    
    // return __frame_buf_write_to_display_area(self, self->display, __frame_buf_current_write_index(self), area, px_map, 
    //     rect2_width(area) * rect2_height(area) * color_mode_bytes_per_px(surface->color_mode));
    
    return result;
}

static code_t __validate_buffer(ibuf_t *buf, len_t required_size) {
    if (buf == NULL) {
        return error(CODE_NULL_REF, "__validate_buffer: provided buffer is NULL");
    } else if (buf->buf == NULL) {
        return error(CODE_NULL_REF, "__validate_buffer: provided buffer has NULL data");
    } else if (buf->size < required_size) {
        return error(CODE_INVALID_SIZE, "__validate_buffer: provided buffer is too small. buf_size=%u, required_size=%u", buf->size, required_size);
    }
    return CODE_SUCCESS;
}

code_t frame_buf_from_display(frame_buf_t *self, struct __display *display, frame_buf_config_t *config) {
    if (config == NULL) {
        config = &FRAME_BUF_CONFIG();
    }
    config->rotation = display->surface.rotation;
    config->display = display;
    code_t result = frame_buf_init(self, display->width, display->height, display->surface.color_mode, config);
    // TODO: hook to rotation_changed event
    return result;
}

code_t frame_buf_init(frame_buf_t *self, display_dim_t width, display_dim_t height, 
    color_mode_t color_mode, frame_buf_config_t *config) {
    if (config == NULL) {
        config = &FRAME_BUF_CONFIG();
    }
    self->width = width;
    self->height = height;
    self->display = config->display;
    self->buffer_offset = config->buffer_offset;
    self->addressing_mode = config->addressing_mode;
    self->is_write_pending = false;
    self->is_locked[0] = false;
    self->is_locked[1] = false;
#if OS_CAPS(IO_DMA)
    self->dma = NULL;
    self->is_writing = false;
    self->auto_update_dma = false;
    self->auto_update_func = NULL;
#endif

    if (self->addressing_mode == DISPLAY_ADDRESSING_MODE_DEFAULT) {
        // TODO: which should take priority, config or display? seems that if the user specified one,
        // that should take priority over whatever the display defaults to...
        if (self->display != NULL) {
            self->addressing_mode = _OR_(self->display->addressing_mode, FRAME_BUF_DEFAULT_ADDRESSING_MODE);
        } else {
            self->addressing_mode = FRAME_BUF_DEFAULT_ADDRESSING_MODE;
        }
    }

#if OS_CAPS(CORE_EVENTS)
    event_init(&self->write_complete);
    event_init(&self->write_aborted);
    event_init(&self->rotation_changed);
    event_init(&self->buffer_swapped);
#endif

    bitdepth_t depth = color_mode_bitdepth(color_mode);
    len_t total_px = width * height;
    len_t buf_len;

    if (depth < 8) {
        divmodu32_result_t divmod = divmodu32(8, depth);
        // -bytes_per_px means px_per_byte
        self->bytes_per_px = -divmod.quotient; 
        buf_len = total_px / -self->bytes_per_px;
    } else {
        divmodu32_result_t divmod = divmodu32(depth, 8);
        self->bytes_per_px = divmod.quotient + (divmod.remainder ? 1 : 0);
        buf_len = self->bytes_per_px * total_px;
    }
    
    if (config->buffers[0] != NULL) {
        try_fail(__validate_buffer(config->buffers[0], buf_len));
        self->buffers[0] = config->buffers[0];
    } else {
        info("frame_buf_init: allocating frame buffer of size %u bytes", buf_len);
        if (self->display != NULL && self->display->alloc_frame_buf_bytes != NULL) {
            self->buffers[0] = ibuf_from_memblock(self->display->alloc_frame_buf_bytes(self->display), DATATYPE_BYTE, true);
        }
        if (self->buffers[0] == NULL) { // display did not provide a buffer
            self->buffers[0] = ibuf_alloc(buf_len, DATATYPE_BYTE);
        }
    }
    
    if (config->buffers[1] != NULL) {
        try_fail(__validate_buffer(config->buffers[1], buf_len));
        self->buffers[1] = config->buffers[1];
    } else if (config->double_buffer) {
        info("frame_buf_init: allocating frame buffer of size %u bytes", buf_len);
        if (self->display != NULL && self->display->alloc_frame_buf_bytes != NULL) {
            self->buffers[1] = ibuf_from_memblock(self->display->alloc_frame_buf_bytes(self->display), DATATYPE_BYTE, true);
        }
        if (self->buffers[1] == NULL) { // display did not provide a buffer
            self->buffers[1] = ibuf_alloc(buf_len, DATATYPE_BYTE);
        }
    } else {
        self->buffers[1] = NULL;
    }

    self->write_buffer = self->buffers[0];
    self->read_buffer = self->buffers[0];
    
    bin_writer_init(&self->writer, self->write_buffer, buf_len, DATABOUNDS_ERROR);
    bin_reader_init(&self->reader, self->read_buffer, buf_len, DATABOUNDS_ERROR);
    
    drawing_surface_config_t sf_config = DRAWING_SURFACE_CONFIG(
        .color_mode = color_mode,
        .draw_px = __frame_buf_draw_px,
        .draw_px_alpha = __frame_buf_draw_px_alpha,
        .fill_rect = __frame_buf_fill_rect,
        .draw = __frame_buf_surface_draw,
        .impl = self
    );

    rect2_t rect = rect2(0, 0, width, height);

    try_fail(drawing_surface_init(&self->surface, DRAWING_SURFACE_TYPE_FRAMEBUF, &rect, &sf_config));
    // drawing_surface_init(&self->surface, rect2(0, 0, width, height),
    //     color_mode, ALPHA_COMPOSITING_NONE,
    //     __frame_buf_draw_px, 
    //     __frame_buf_draw_px_alpha,
    //     __frame_buf_fill_rect,
    //     __frame_buf_surface_draw);
    // // TODO: should impl be requried to pass in?
    // self->surface.impl = self;

    frame_buf_set_rotation(self, config->rotation);

#if OS_CAPS(IO_DMA)
    if (config->dma_config.use_dma) {
        try_fail(frame_buf_config_dma(self, &config->dma_config));
    }
#endif

    return CODE_SUCCESS;
}

void frame_buf_set_rotation(frame_buf_t *self, drawing_surface_rotation_t rotation) {
    self->rotation = rotation;
    drawing_surface_rotate(&self->surface, rotation);
#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->rotation_changed, self, NULL);
#endif
}

bool frame_buf_is_locked(frame_buf_t *self) {
    return self->is_locked[__frame_buf_current_write_index(self)];
}

static code_t __frame_buf_lock(frame_buf_t *self, sindex_t index) {
    validatec(__buf_index_is_valid(self, index), CODE_INDEX_OUT_OF_RANGE);
    
    if (self->is_locked[index]) {
        return CODE_RESOURCE_UNAVAILABLE;
    }
    self->is_locked[index] = true;
    return CODE_SUCCESS;
}

static code_t __frame_buf_unlock(frame_buf_t *self, sindex_t index) {
    validatec(__buf_index_is_valid(self, index), CODE_INDEX_OUT_OF_RANGE);

    if (self->is_locked[index]) {
        self->is_locked[index] = false;
        return CODE_SUCCESS;
    } else {
        return CODE_NO_CHANGE;
    }
}

#if OS_CAPS(IO_DMA)

static void __frame_buf_auto_update_handler(timed_func_t *timer) {
    frame_buf_t *self = (frame_buf_t *)timer->state;
    self->is_writing = false;
    __frame_buf_unlock(self, __frame_buf_dma_index(self));

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->write_complete, self, NULL);
#endif

    try(drawing_surface_async_draw_completed(&self->surface));

    if (self->auto_update_dma || self->is_write_pending) {
        // not sure auto-update makes sense, it has no way to synchronize with the drawing calls
        // to ensure the frame buffer is in a consistent state when the dma is triggered
        frame_buf_write_to_display(self, self->display);
    }
}

static void __frame_buf_dma_finished(event_args_t *eargs) {
    frame_buf_t *self = (frame_buf_t *)eargs->state;

    if (!self->is_writing) {
        // TODO: this could be a legitimate case if the user calls frame_buf_update manually, that will
        // call this function if it catches the frame when the dma completes and somehow this event has
        // not been raised yet. need to consider further
        if (self->dma->on_finished.subscriber_count > 0) {
            // for now only warn if we've also subscribed to the dma event, otherwise it is a legit case
            // of manual update polling
            warn("__frame_buf_dma_finished: DMA finished event received, but frame buffer is not marked as writing via DMA");
        }
        return;
    }

    if (self->auto_update_func != NULL) {
        self->auto_update_func->trigger.ticks = 1;
        timed_func_reregister(self->auto_update_func->id, self->auto_update_func);
        // frame_buf_write_to_display(self, self->display);
    } else {
        // TODO: this should probably just use the auto_update_func regardless. this introduces
        // a chance that the event handler does too much work on an IRQ context
        self->is_writing = false;
        sindex_t buf_index = __frame_buf_dma_index(self);
        if (__buf_index_is_invalid(self, buf_index)) {
            warn("frame_buf_dma_finished: no dma index found, cannot unlock frame buffer");
            return;
        }
        try(__frame_buf_unlock(self, buf_index)); // !buf_index assumes we will only ever have up to 2 buffers

#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->write_complete, self, NULL);
#endif

        try(drawing_surface_async_draw_completed(&self->surface));

        if (self->auto_update_dma || self->is_write_pending) {
            // not sure auto-update makes sense, it has no way to synchronize with the drawing calls
            // to ensure the frame buffer is in a consistent state when the dma is triggered
            // __frame_buf_write_to_display(self, self->display, !buf_index);
            rect2_t rect = drawing_surface_get_rect(&self->surface, true);
            // not through try(): it logs, and an unplugged display (CODE_NOT_CONNECTED)
            // is not an error. anything else was logged where it happened.
            (void)__frame_buf_write_to_display_area(self, self->display, __frame_buf_next_write_index(self), &rect, self->writer.data->buf, self->writer.data->size);
        }
    }
}

// The DMA transfer of a frame was stopped before it finished. An abort is an explicit
// "stop", so this only cleans up and nothing restarts by itself:
//  - the frame is not reported as written (no write_complete, no draw-completed on the
//    surface). write_aborted is emitted instead.
//  - a write that was waiting for this one to finish is dropped, and auto-update does not
//    send another frame. the auto_update_dma setting itself is left alone: the next
//    explicit write starts things again.
//  - the buffers are unlocked, so that next write can happen.
static void __frame_buf_dma_aborted(event_args_t *eargs) {
    frame_buf_t *self = (frame_buf_t *)eargs->state;

    if (self == NULL || !self->is_writing) {
        return;
    }

    warn("frame_buf: the DMA transfer of a frame was aborted, the frame is lost");

    self->is_writing = false;
    self->is_write_pending = false;
    for (sindex_t i = 0; i < 2; i++) {
        if (self->buffers[i] != NULL && self->is_locked[i]) {
            self->is_locked[i] = false;
        }
    }

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->write_aborted, self, NULL);
#endif
}

// Stops using the DMA channel the frame buffer has, leaving the frame buffer in a state
// where the next frame can be written (by DMA again once one is set up, or by a blocking
// write if not):
//  - a transfer in flight is aborted. the DMA layer cleans up the peripheral (CS).
//  - the frame buffer's own record of that transfer is cleared and its buffers unlocked.
//    the frame that was being sent is lost; nothing is reported as drawn.
//  - the finished handler is unsubscribed.
//  - with release=true the channel is given back for others to claim. with release=false
//    it is only deactivated and stays ours, to be set up again.
// self->dma is NULL afterwards either way. every step is attempted even if one fails, and
// the first failure is returned.
static code_t __frame_buf_dma_detach(frame_buf_t *self, bool release) {
    if (self->dma == NULL) {
        return CODE_NO_CHANGE;
    }

    code_t result = CODE_SUCCESS;
    dma_channel_t *dma = self->dma;

    if_not_try(dma_ch_abort(dma)) {
        result = _os_code;
    }

    self->is_writing = false;
    self->is_write_pending = false;
    for (sindex_t i = 0; i < 2; i++) {
        if (self->buffers[i] != NULL && self->is_locked[i]) {
            self->is_locked[i] = false;
        }
    }

#if OS_CAPS_AND(IO_IRQ, CORE_EVENTS)
    event_unsubscribe(&dma->on_finished, __frame_buf_dma_finished);
    event_unsubscribe(&dma->on_aborted, __frame_buf_dma_aborted);
#endif

    if_not_try(release ? dma_ch_release(dma) : dma_ch_deactivate(dma)) {
        if (result == CODE_SUCCESS) {
            result = _os_code;
        }
    }

    self->dma = NULL;
    return result;
}

// Sets, changes or clears the DMA channel a frame buffer sends its frames with.
//
//   use_dma = false            stop using DMA and give the channel back. frames go out
//                              with a blocking write from then on.
//   use_dma, dma = NULL        claim any free channel.
//   use_dma, dma = a channel   use that one. the caller has claimed it; the frame buffer
//                              owns it from here and releases it when it stops using it.
//   reinit = true              needed to change anything when a channel is already set.
//                              passing the channel the frame buffer already has keeps it
//                              (deactivate and set up again); anything else releases it.
//
// A transfer in flight is aborted and that frame is lost: wait for it first
// (frame_buf_await) if that matters. If setting the new channel up fails part way, the
// frame buffer is left with no DMA rather than a half-configured channel.
code_t frame_buf_config_dma(frame_buf_t *self, framebuf_dma_config_t *dma_config) {
    validatec(self != NULL, CODE_NULL_REF);
    // dma_config must be provided even if we are trying to clear the dma channel
    // passing a NULL is too ambiguous as to whether we want to clear or if it was an error of some sort.
    // there is a clear 'use_dma' flag in the config to indicate whether dma is desired or not
    validatec(dma_config != NULL, CODE_NULL_REF);

    // true when the channel being set up is one this function claimed, or one the frame
    // buffer already owned. either way it is ours to release if the set-up fails.
    bool keep_channel = false;

    if (self->dma != NULL) {
        if (!dma_config->reinit) {
            if (dma_config->use_dma && dma_config->dma == self->dma) {
                warn("frame_buf already has dma channel%i set", self->dma->channel);
                return CODE_NO_CHANGE;
            }
            return error(CODE_INVALID_ARGS, "frame_buf already has dma channel set and reinit not requested");
        }

        keep_channel = dma_config->use_dma && dma_config->dma == self->dma;
        if_not_try(__frame_buf_dma_detach(self, !keep_channel)) {
            // self->dma is NULL now. if we were keeping the channel it is in an unknown
            // state, so give it back rather than build on it.
            code_t result = _os_code;
            if (keep_channel) {
                try(dma_ch_release(dma_config->dma));
            }
            return error(result, "frame_buf_config_dma: failed to stop using the current dma channel");
        }

        if (!dma_config->use_dma) {
            return CODE_SUCCESS;
        }
    } else if (!dma_config->use_dma) {
        // we have no dma and none is requested
        return CODE_NO_CHANGE;
    }

    // a channel is wanted, and the frame buffer has none at this point
    if (dma_config->dma == NULL) {
        try_fail(board_claim_available_dma_ch(board_get_local(), &self->dma));
    } else {
        self->dma = dma_config->dma;
    }

    if (self->dma == NULL) {
        return error(CODE_INVALID_ARGS, "frame_buf_config_dma: no dma channel available");
    }

    //! from here on a failure goes to `cleanup`, which leaves the frame buffer without DMA
    code_t result = CODE_SUCCESS;

    try_cleanup(dma_ch_change_periph(self->dma, DMA_TARGET_SRC, DMA_PERIPH_RAM, self->reader.data->buf));

    // TODO: DMA_WORD_SIZE? can we speed up tranfer by using 16 or 32 bit transfers?
    // TODO: we intentionally don't apply the frame_buf_offset here (mainly due to how ssd1306 works and the need for an extra byte at the start of the transfer)
    // we can make this configurable later if there's ever a use case for not wanting to include the offset bytes in the dma transfer
    self->auto_update_dma = dma_config->auto_update_dma;

    if (self->auto_update_dma) {
        if (dma_config->auto_update_func != NULL) {
            // a reinit passes back the function the frame buffer already has. only free
            // the old one when it really is being replaced.
            if (self->auto_update_func != NULL && self->auto_update_func != dma_config->auto_update_func) {
                TRY_FREE(self->auto_update_func);
            }
            self->auto_update_func = dma_config->auto_update_func;
        } else if (self->auto_update_func == NULL) {
            warn("frame_buf_set_dma: auto_update_dma is set, but auto_update_func is not set, allocating default timed_func_t");
            self->auto_update_func = MALLOC0(sizeof(timed_func_t));
            if (self->auto_update_func == NULL) {
                result = error(CODE_ALLOC_FAIL, "frame_buf_config_dma: no memory for the auto update function");
                goto cleanup;
            }
        }

        timed_func_init(self->auto_update_func, TIMED_TRIGGER_DELAY, TIMED_ARGS_TICKS(1), 
            TIMED_REPEAT_NONE, TIMED_ARGS_NONE, __frame_buf_auto_update_handler, self);
    } else {
        if (self->auto_update_func != NULL) {
            TRY_FREE(self->auto_update_func);
            self->auto_update_func = NULL;
        }
    }

#if OS_CAPS_AND(IO_IRQ, CORE_EVENTS)
    event_subscribe(&self->dma->on_finished, __frame_buf_dma_finished, self);
    event_subscribe(&self->dma->on_aborted, __frame_buf_dma_aborted, self);
    try_cleanup(dma_ch_irq_set_enabled(self->dma, true));
#endif

    if (_ALL_(dma_config, dma_config->dest_type != DMA_PERIPH_NONE, dma_config->dest)) {
        try_cleanup(frame_buf_set_dma_target(self, dma_config->dest_type, dma_config->dest));
    }

    return CODE_SUCCESS;

cleanup:
    // the channel is ours by now, whichever way it arrived (see the function comment), so
    // it is released. frames fall back to the blocking write until DMA is configured again.
    try(__frame_buf_dma_detach(self, true));
    return error(result, "frame_buf_config_dma: failed to set up dma, the frame buffer now has none");
}

code_t frame_buf_set_dma_target(frame_buf_t *self, dma_periph_type_t dest_type, void *dest) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->dma != NULL, CODE_INVALID_STATE);

    return dma_ch_change_dst(self->dma, dest_type, dest);
}

static code_t __verify_dma_ready_to_start(frame_buf_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatecs(self->dma != NULL, CODE_NULL_REF, "frame buffer has no dma channel assigned");

    if (dma_ch_is_busy(self->dma)) {
        return CODE_RESOURCE_UNAVAILABLE;
    }
    
    if (dma_ch_is_active(self->dma)) {
        return CODE_SUCCESS;
    }
    
    if (!dma_ch_can_activate(self->dma)) {
        return CODE_INVALID_STATE;
    }

    return dma_ch_activate(self->dma, DMA_WORD_SIZE_8, self->reader.data->size);
}

#endif

static code_t __set_buffers(frame_buf_t *self, ibuf_t *write_buf, ibuf_t *read_buf) {
    validatec(self != NULL && (write_buf != NULL || read_buf != NULL), CODE_NULL_REF);

    code_t result = CODE_SUCCESS;
    
    if (write_buf != NULL && write_buf == self->write_buffer) {
        // already the current buffer
        result = CODE_NO_CHANGE;
    } else if (write_buf != NULL) {
        self->write_buffer = write_buf;
    }

    if (read_buf != NULL && read_buf == self->read_buffer) {
        // already the current buffer
        if (result == CODE_SUCCESS) {
            result = CODE_PARTIAL_SUCCESS;
        } else {
            result = CODE_NO_CHANGE;
        }
    } else if (read_buf != NULL) {
        self->read_buffer = read_buf;
        if (result != CODE_SUCCESS) {
            result = CODE_PARTIAL_SUCCESS;
        }
    }

    try_fail_seq(
        bin_writer_change_buffer(&self->writer, self->write_buffer, self->write_buffer->size, true),
        bin_reader_change_buffer(&self->reader, self->read_buffer, self->read_buffer->size, true));

#if OS_CAPS(IO_DMA)
    if (self->dma != NULL) {
        try_fail(dma_ch_change_src(self->dma, DMA_PERIPH_RAM, self->read_buffer->buf));
    }
#endif

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->buffer_swapped, self, NULL);
#endif

    return result;
}

code_t frame_buf_set_active_buffers(frame_buf_t *self, void *write_buffer, void *read_buffer) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(write_buffer != NULL || read_buffer != NULL, CODE_NULL_REF);

    sindex_t ix_cur_write = write_buffer == NULL ? INDEX_INVALID : __frame_buf_current_write_index(self);
    sindex_t ix_cur_read = read_buffer == NULL ? INDEX_INVALID : __frame_buf_current_read_index(self);
    sindex_t ix_write_buf = INDEX_INVALID;
    sindex_t ix_read_buf = INDEX_INVALID;

    if (ix_cur_write != INDEX_INVALID && self->is_locked[ix_cur_write]) {
        return error(CODE_INVALID_ACTION, "frame_buf_set_active_buffer: write frame buffer is locked");
    }
    if (ix_cur_read != INDEX_INVALID && self->is_locked[ix_cur_read]) {
        return error(CODE_INVALID_ACTION, "frame_buf_set_active_buffer: read frame buffer is locked");
    }

    for (int i = 0; i < CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS; i++) {
        if (write_buffer != NULL && self->buffers[i]->buf == write_buffer) {
            if (self->is_locked[i]) {
                return error(CODE_INVALID_ACTION, "frame_buf_set_active_buffer: frame buffer is locked");
            }
            if (ix_write_buf != INDEX_INVALID) {
                warn("frame_buf_set_active_buffer: multiple write buffers found");
            }
            ix_write_buf = i;
        }
        if (read_buffer != NULL && self->buffers[i]->buf == read_buffer) {
            if (self->is_locked[i]) {
                return error(CODE_INVALID_ACTION, "frame_buf_set_active_buffer: frame buffer is locked");
            }
            if (ix_read_buf != INDEX_INVALID) {
                warn("frame_buf_set_active_buffer: multiple write buffers found");
            }
            ix_read_buf = i;
        }
    }

    if (write_buffer != NULL && ix_write_buf == INDEX_INVALID) {
        return error(CODE_INVALID_ACTION, "frame_buf_set_active_buffer: write frame buffer not found");
    }
    if (read_buffer != NULL && ix_read_buf == INDEX_INVALID) {
        return error(CODE_INVALID_ACTION, "frame_buf_set_active_buffer: read frame buffer not found");
    }

    return __set_buffers(self, 
        write_buffer == NULL ? NULL : self->buffers[ix_write_buf], 
        read_buffer == NULL ? NULL : self->buffers[ix_read_buf]);
}

static code_t __frame_buf_swap_buffers(frame_buf_t *self) {
    if (!self->is_locked[__frame_buf_current_write_index(self)]) {
        return error(CODE_INVALID_ACTION, "frame_buf_swap_buffers: frame buffer is not locked");
    }
    
    sindex_t ix_cur = __frame_buf_current_write_index(self);
    sindex_t ix_next = __frame_buf_next_write_index(self);

    if (ix_next < 0 || ix_next >= CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS || ix_cur == ix_next) {
        return error(CODE_NULL_REF, "frame_buf_swap_buffers: no second buffer to swap to");
    }

    return __set_buffers(self, self->buffers[ix_next], self->buffers[ix_cur]);
}

code_t frame_buf_update(frame_buf_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->display != NULL, CODE_NULL_REF);

#if OS_CAPS(IO_DMA)
    if (self->dma != NULL) {
        if (self->dma->irq != NULL) {
            if (self->dma->on_finished.subscriber_count > 0) {
                warn("frame_buf_update: dma->irq is not NULL and on_finished appears to be subscribed. manual update may result in double event triggering");
            } else {
                warn("frame_buf_update: dma->irq is not NULL but on_finished appears to not be subscribed.");
            }
        }

        if (self->is_writing) {
            if (self->dma != NULL) {
                if (dma_ch_is_busy(self->dma)) {
                    return CODE_IN_PROGRESS;
                } else {
                    // dma was writing and is no longer busy, manually trigger the write complete event
                    event_args_t eargs = {
                        .event = &self->dma->on_finished,
                        .sender = self,
                        .args = NULL,
                        .state = self,
                        .return_code = CODE_SUCCESS,
                        .result = NULL
                    };
                    __frame_buf_dma_finished(&eargs);
                }
            } 
        }
        return CODE_SUCCESS;
    } else
#endif
    if (self->is_writing) {
        // The frame buffer is currently being written to, but should be synchronously updated,
        // so if we reach this it indicates it came from another context attempting to update while a write is in progress?
        // warn about this situation?
        warn("frame_buf_update: attempted to update while a synchronous write is in progress");
        return CODE_IN_PROGRESS;
    } else {
        return CODE_NO_CHANGE;
    }
}

// Tears down and sets up again the DMA channel the frame buffer already has, keeping the
// channel, its destination and the auto-update settings. For getting out of a state where
// transfers have stopped completing.
//
// A frame being sent is given a second to finish. If it doesn't, it is aborted and lost.
code_t frame_buf_dma_reinit(frame_buf_t *self) {
    validate_not_null(self, self->dma);

    if (self->is_writing) {
        // the transfer may be done with only its completion missed: pick that up first
        try(frame_buf_update(self));

        if (frame_buf_is_locked(self) && frame_buf_await(self, TICKS_FROM_SEC(1)) != CODE_SUCCESS) {
            warn("frame_buf_dma_reinit: the frame in flight did not finish, aborting it");
        }
    }

    // read these before the config call: it clears the channel's peripherals
    framebuf_dma_config_t dma_cfg = FRAMEBUF_DMA_CONFIG();
    dma_cfg.dest_type = self->dma->dst.type;
    dma_cfg.dest = self->dma->dst.impl;
    dma_cfg.dma = self->dma;
    dma_cfg.use_dma = true;
    dma_cfg.reinit = true;
    dma_cfg.auto_update_dma = self->auto_update_dma;
    dma_cfg.auto_update_func = self->auto_update_func;

    return frame_buf_config_dma(self, &dma_cfg);
}

float frame_buf_get_write_progress(frame_buf_t *self) {
    validatec(self != NULL, CODE_NULL_REF);

#if OS_CAPS(IO_DMA)
    if (self->dma != NULL) {
        if (self->is_writing) {
            len_t remaining = hal_dma_ch_get_transfer_remaining(self->dma);
            return 1.0f - ((float)remaining / (float)self->reader.data->size);
        } else {
            return 0.0f;
        }
    }
#else
    // TODO: shouldn't currently be reaching here without some sort of asynchronous write capability (i.e. DMA)
    // if user code calls this function without DMA support, it will always return 0.0f as no progress can be tracked.
    // we could in theory track/report progress on underlying the bin_writer, but that is not implemented yet
    // and would only be useful from a separate core or execution context that could monitor the progress independently.
    return 0.0f;
#endif
}

code_t frame_buf_await(frame_buf_t *self, ticks_t timeout) {
    if (timeout == 0) {
        while (frame_buf_is_locked(self)) {
            nop();
        }
        return CODE_SUCCESS;
    } else {
        ticks_t start = get_ticks();
        code_t result = CODE_SUCCESS;
        while (frame_buf_is_locked(self)) {
            nop();
            if (timeout > 0 && get_ticks() - start > timeout) {
                result = CODE_TIMEOUT;
                break;
            }
        }
        return result;
    }
}


#endif