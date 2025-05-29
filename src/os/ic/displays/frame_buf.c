#include "t3/ic/displays/frame_buf.h"
#include "t3/ic/displays/display.h"
#include "t3/core/log.h"
#include "t3/gui/color.h"


#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)



// static const len_t __buf_len = sizeof(color_t);
#define __buf_len (CFG_MOD_COLOR_MAX_BITDEPTH / 4)
static byte_t __px_buf[__buf_len] = {0}; // should this be sizeof(color_t) as well?
static len_t __px_cnt;
static len_t __bits_per_px;
static len_t __total_px;
static pt1_t __px_offset;


static code_t __frame_buf_set_dma(frame_buf_t *self, frame_buf_config_t *config);
static code_t __frame_buf_write_to_display(frame_buf_t *self, display_t *display, uint8_t buf_index);

static sindex_t __frame_buf_current_index(frame_buf_t *self) {
    if (self->active_buffer == self->buffers[0]) {
        return 0;
    } else if (self->active_buffer == self->buffers[1]) {
        return 1;
    } else {
        return INDEX_INVALID; // should never happen, but just in case
    }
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
    if (self->bytes_per_px < 0) {
        // TODO: this assumes ram is storead in "COL/PAGE" order, where there is a column per 
        // horizontal px, and a pager per 8 vertical px. This is the case for most displays
        // but maybe not all? if not, this will need to be adjusted and a parameter will
        // need to be set to indicate the order of bits, i.e. COL_PAGE vs ROW_PAGE
        bin_writer_select(&self->writer, rect2_width(&self->surface.rect), 1, (databounds_t) {
            .xoffset = x0,
            .yoffset = y0 / (-self->bytes_per_px),
            .width = width,
            .height = height / (-self->bytes_per_px),
            .bounds_behavior = DATABOUNDS_ERROR
        });
        
    } else {
        bin_writer_select(&self->writer, rect2_width(&self->surface.rect), self->bytes_per_px, (databounds_t) {
            .xoffset = x0,
            .yoffset = y0,
            .width = width,
            .height = height,
            .bounds_behavior = DATABOUNDS_ERROR
        });
    }
    self->reader.selection = self->writer.selection;
    self->reader.pos = 0;
}

static code_t __frame_buf_draw_px_alpha(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color, uint8_t alpha) {
    if (alpha == 0) {
        return CODE_SUCCESS;
    }
    if (x < 0 || x >= rect2_width(&surface->rect) || y < 0 || y >= rect2_height(&surface->rect) ) {
        return CODE_UNHANDLED;
    }
    

    frame_buf_t *self = surface->impl;

    bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);
    slen_t bytes_per_px = bitdepth / 8;
    __frame_buf_set_addr_win(self, x, y, 1, 1);

    if (bitdepth == 1) {
        // TODO: this makes big assumptions about the ram format of the display
        // currently this assumes "Vertical Addressimg Mode" in the way that it works
        // for the ssd1309. This may not be the case for all displays, and this will
        // need to be adjusted and a parameter will need to be set to indicate
        // the order of bits, i.e. COL_PAGE vs ROW_PAGE
        divmodu32_result_t divmod = divmodu32(y, 8);
        pt1_t buf_index = (x * (self->height / 8)) + divmod.quotient;
        byte_t px_data = ((byte_t*)self->writer.data->buf)[buf_index];

        if (color_meets_mono_threshold(color)) {
            px_data |= (0x01 << divmod.remainder);
        } else {
            px_data &= ~(0x01 << divmod.remainder);
        }

        (((byte_t*)self->writer.data->buf)[buf_index]) = px_data;
    } else if (bitdepth < 8) {
        // TODO: COLOR_MODE_GRAY111
    } else {
        if (__bits_per_px % 8 > 0) {
            // TODO: COLOR_MODE_RGB444, etc.
        } else {
            // good ol fashioned 8-bit-based color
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
                px_len = color_get_bytes(&blended_color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
            } else {
                px_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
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
    
    // frame_buf_t *self = surface->impl;

    // bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);

    // if (bitdepth == 1) {
    //     // TODO: this makes big assumptions about the ram format of the display
    //     // currently this assumes "Vertical Addressimg Mode" in the way that it works
    //     // for the ssd1309. This may not be the case for all displays, and this will
    //     // need to be adjusted and a parameter will need to be set to indicate
    //     // the order of bits, i.e. COL_PAGE vs ROW_PAGE
    //     divmodu32_result_t divmod = divmodu32(y, 8);
    //     pt1_t buf_index = (x * (self->height / 8)) + divmod.quotient;
    //     byte_t px_data = ((byte_t*)self->writer.data->buf)[buf_index];

    //     if (color_meets_mono_threshold(color)) {
    //         px_data |= (0x01 << divmod.remainder);
    //     } else {
    //         px_data &= ~(0x01 << divmod.remainder);
    //     }

    //     (((byte_t*)self->writer.data->buf)[buf_index]) = px_data;
    // } else if (bitdepth < 8) {
    //     // TODO: COLOR_MODE_GRAY111
    // } else {
    //     if (__bits_per_px % 8 > 0) {
    //         // TODO: COLOR_MODE_RGB444, etc.
    //     } else {
    //         // good ol fashioned 8-bit-based color
    //         __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
    //         __frame_buf_set_addr_win(self, x, y, 1, 1);

    //         byte_t px_read[__buf_len];
    //         if (bin_read_selection(&self->reader, 0, 1, &px_read) < __buf_len) {
    //             error(CODE_ERROR, "frame_buf: unable to read from frame buffer");
    //         }

    //         bin_fill_selection(&self->writer, __px_buf, __buf_len);
    //     }
    // }
    
    // return CODE_SUCCESS;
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
        if ((__total_px / 8) == self->writer.data->size) {
            // fill the entire frame buffer with the color
            if (color_meets_mono_threshold(color)) {
                memset(self->writer.data->buf, 0xff, self->writer.data->size);
            } else {
                memset(self->writer.data->buf, 0x00, self->writer.data->size);
            }
            return CODE_SUCCESS;
        }
        
        // TODO: this makes big assumptions about the ram format of the display
        // currently this assumes "Vertical Addressimg Mode" in the way that it works
        // for the ssd1309. This may not be the case for all displays, and this will
        // need to be adjusted and a parameter will need to be set to indicate
        // the order of bits, i.e. COL_PAGE vs ROW_PAGE
        divmodu32_result_t divmod = divmodu32(y, 8);
        pt1_t ybyte_start = divmod.quotient;
        pt1_t ybit_start = divmod.remainder;
        divmod = divmodu32(y + h, 8);
        pt1_t ybyte_end = divmod.quotient;
        pt1_t ybit_end = divmod.remainder;

        byte_t px_data = 0;
        pt1_t bit = 0, bit_start = 0, bit_end = 0;
        bool is_color = color_meets_mono_threshold(color);

        pt1_t buf_index, y_start_index, x_start_index, bx, by;

        for (bx = x; bx < (x + w); bx++) {
            for (by = ybyte_start; by <= ybyte_end; by++) {
                buf_index = (bx * (self->height / 8)) + by;

                bit_start = by == ybyte_start ? ybit_start : 0;
                bit_end = by == ybyte_end ? ybit_end : 8;

                // start with the current data in the frame buffer to blend in the new color
                px_data = ((byte_t*)self->writer.data->buf)[buf_index];

                for (bit = bit_start; bit < bit_end; bit++) {
                    if (is_color) {
                        px_data |= (0x01 << bit);
                    } else {
                        px_data &= ~(0x01 << bit);
                    }
                }
                
                // write the new color data back to the frame buffer
                ((byte_t*)self->writer.data->buf)[buf_index] = px_data;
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
            bin_fill_selection(&self->writer, __px_buf, bytes_per_px);
        }
    }

    return CODE_SUCCESS;
}

code_t frame_buf_from_display(frame_buf_t *self, struct __display *display, frame_buf_config_t *config) {
    if (config == NULL) {
        config = &FRAME_BUF_CONFIG();
    }
    config->rotation = display->rotation;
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
    self->is_write_pending = false;
#if OS_CAPS(IO_DMA)
    self->dma = NULL;
    self->is_dma_writing = false;
    self->auto_update_dma = false;
#endif

#if OS_CAPS(CORE_EVENTS)
    event_init(&self->write_complete);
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
        self->buffers[0] = config->buffers[0];
    } else {
        self->buffers[0] = bytes_alloc(buf_len);
    }
    
        if (config->buffers[1] != NULL) {
            self->buffers[1] = config->buffers[1];
        } else if (config->double_buffer) {
            self->buffers[1] = bytes_alloc(buf_len);
        } else {
            self->buffers[1] = NULL;
        }

    self->active_buffer = self->buffers[0];
    
    bin_writer_init(&self->writer, self->active_buffer->ibuf, buf_len, DATABOUNDS_ERROR);
    bin_reader_init(&self->reader, self->active_buffer->ibuf, buf_len, DATABOUNDS_ERROR);
    
    drawing_surface_init(&self->surface, rect2(0, 0, width, height), 
        color_mode, ALPHA_COMPOSITING_NONE,
        __frame_buf_draw_px, 
        __frame_buf_draw_px_alpha,
        __frame_buf_fill_rect);
    // TODO: should impl be requried to pass in?
    self->surface.impl = self;

    frame_buf_set_rotation(self, config->rotation);

#if OS_CAPS(IO_DMA)
    if (config->use_dma) {
        __frame_buf_set_dma(self, config);
    }
#endif

    return CODE_SUCCESS;
}

void frame_buf_set_rotation(frame_buf_t *self, display_rotation_t rotation) {
    self->rotation = rotation;
    if (self->rotation == DISPLAY_ROTATION_90 || self->rotation == DISPLAY_ROTATION_270) {
        self->surface.rect = rect2(0, 0, self->height, self->width);
    } else {
        self->surface.rect = rect2(0, 0, self->width, self->height);
    }

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->rotation_changed, self, NULL);
#endif
}

bool frame_buf_is_locked(frame_buf_t *self) {
    return self->is_locked[__frame_buf_current_index(self)];
}

static code_t __frame_buf_lock(frame_buf_t *self, uint8_t index) {
    if (self->is_locked[index]) {
        return CODE_RESOURCE_UNAVAILABLE;
    }
    self->is_locked[index] = true;
    return CODE_SUCCESS;
}

static code_t __frame_buf_unlock(frame_buf_t *self, uint8_t index) {
    if (self->is_locked[index]) {
        self->is_locked[index] = false;
        return CODE_SUCCESS;
    } else {
        return CODE_INVALID_ACTION;
    }
}

#if OS_CAPS(IO_DMA)

static void __frame_buf_auto_update_handler(timed_func_t *timer) {
    frame_buf_t *self = (frame_buf_t *)timer->state;
    self->is_dma_writing = false;
    __frame_buf_unlock(self, __frame_buf_dma_index(self));

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->write_complete, self, NULL);
#endif

    if (self->auto_update_dma || self->is_write_pending) {
        // not sure auto-update makes sense, it has no way to synchronize with the drawing calls
        // to ensure the frame buffer is in a consistent state when the dma is triggered
        frame_buf_write_to_display(self, self->display);
    }
}

static void __frame_buf_dma_finished(event_args_t *eargs) {
    frame_buf_t *self = (frame_buf_t *)eargs->state;

    if (self->auto_update_func != NULL) {
        self->auto_update_func->trigger.ticks = 1;
        timed_func_reregister(self->auto_update_func->id, self->auto_update_func);
        // frame_buf_write_to_display(self, self->display);
    } else {
        // TODO: this should probably just use the auto_update_func regardless. this introduces
        // a chance that the event handler does too much work on an IRQ context
        self->is_dma_writing = false;
        sindex_t buf_index = __frame_buf_dma_index(self);
        if (buf_index < 0) {
            warn("frame_buf_dma_finished: no dma index found, cannot unlock frame buffer");
            return;
        }
        __frame_buf_unlock(self, buf_index); // !buf_index assumes we will only ever have up to 2 buffers

#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->write_complete, self, NULL);
#endif
        if (self->auto_update_dma || self->is_write_pending) {
            // not sure auto-update makes sense, it has no way to synchronize with the drawing calls
            // to ensure the frame buffer is in a consistent state when the dma is triggered
            __frame_buf_write_to_display(self, self->display, !buf_index);
        }
    }
}

static code_t __frame_buf_set_dma(frame_buf_t *self, frame_buf_config_t *config) {
    if (self->dma != NULL && config->dma == self->dma) {
        warn("frame_buf already has dma channel%i set", self->dma->channel);
        return CODE_NO_CHANGE;
    } else if (self->dma != NULL) {
        // TODO: release previous dma channel
#if OS_CAPS_AND(IO_IRQ, CORE_EVENTS)
        dma_ch_irq_set_enabled(self->dma, false);
        event_unsubscribe(&self->dma->on_finished, __frame_buf_dma_finished);
#endif
        board_release_dma_ch(&BOARD_LOCAL, self->dma->channel);
        self->dma = NULL;

        if (config->dma == NULL) {
            return CODE_SUCCESS;
        }
    }

    code_t result = CODE_SUCCESS;

    if (config->dma == NULL) {
        try_fail(board_claim_available_dma_ch(board_get_local(), &self->dma));
    } else {
        self->dma = config->dma;
    }
    // MSG_ON_FAILURE("failed to claim available dma channel");

    dma_periph_type_t dma_dest_type = DMA_PERIPH_NONE;
    void *dma_dest = NULL;

    if (self->display->bus.custom_interface != NULL && 
        self->display->bus.custom_interface->get_dma_dst != NULL) {
        if_not_try(self->display->bus.custom_interface->get_dma_dst(&self->display->bus, &dma_dest_type, &dma_dest)) {
            dma_dest = NULL;
            dma_dest_type = DMA_PERIPH_NONE;
        }
    }

    if (dma_dest == NULL || dma_dest_type == DMA_PERIPH_NONE) {
        if (self->display->bus.interface == DISPLAY_BUS_INTERFACE_SPI4 || 
            self->display->bus.interface == DISPLAY_BUS_INTERFACE_SPI3) {
            spi_slave_t *slave = self->display->bus.impl;
            dma_dest_type = DMA_PERIPH_SPI_SLAVE; 
            spi_slave_inst_num_t slave_inst = {
                .spi_inst_num = slave->bus->inst_num,
                .slave_inst_num = slave->inst_num
            };
            dma_dest = &slave_inst;
        } else if (self->display->bus.interface == DISPLAY_BUS_INTERFACE_I2C ||
            self->display->bus.interface == DISPLAY_BUS_INTERFACE_I2C_HS) {
            i2c_dev_t *i2c_dev = self->display->bus.impl;
            dma_dest_type = DMA_PERIPH_I2C;
            dma_dest = i2c_dev;
        } else {
            return error(CODE_INVALID_ARGS, "unable to determine dma peripheral type for display_bus interface %u", self->display->bus.interface);
        }
    }

    // TODO: DMA_WORD_SIZE?
    try_fail(dma_ch_activate(self->dma, DMA_PERIPH_RAM, self->writer.data->buf, 
        dma_dest_type, dma_dest, DMA_WORD_SIZE_8, self->writer.data->size));


    if (config->auto_update_dma) {
        if (config->auto_update_func == NULL) {
            warn("frame_buf_set_dma: auto_update_dma is set, but auto_update_func is not set, allocating default timed_func_t");
            config->auto_update_func = mem->alloc(sizeof(timed_func_t));

            if (config->auto_update_func == NULL) {
                self->auto_update_dma = false;
                return error(CODE_ALLOC_FAIL, "failed to alloc timed_func_t");
            }
        }

        self->auto_update_func = config->auto_update_func;
        self->auto_update_dma = config->auto_update_dma;

        timed_func_init(self->auto_update_func, TIMED_TRIGGER_DELAY, TIMED_ARGS_TICKS(1), 
            TIMED_REPEAT_NONE, TIMED_ARGS_NONE, __frame_buf_auto_update_handler, self);
    }

#if OS_CAPS_AND(IO_IRQ, CORE_EVENTS)
    event_subscribe(&self->dma->on_finished, __frame_buf_dma_finished, self);
    dma_ch_irq_set_enabled(self->dma, true);
#endif

    return result;
}
#endif

static code_t __frame_buf_swap_buffers(frame_buf_t *self) {
    if (!self->is_locked[__frame_buf_current_index(self)]) {
        return error(CODE_INVALID_ACTION, "frame_buf_swap_buffers: frame buffer is not locked");
    }
    
    if (self->buffers[1] == NULL) {
        return error(CODE_NULL_REF, "frame_buf_swap_buffers: no second buffer to swap to");
    }

    if (__frame_buf_current_index(self) == 0) {
        self->active_buffer = self->buffers[1];
    } else {
        self->active_buffer = self->buffers[0];
    }

    bin_writer_change_buffer(&self->writer, self->active_buffer->ibuf, self->active_buffer->size, true);
    bin_reader_change_buffer(&self->reader, self->active_buffer->ibuf, self->active_buffer->size, true);

#if OS_CAPS(IO_DMA)
    if (self->dma != NULL) {
        try_fail(dma_ch_change_src(self->dma, DMA_PERIPH_RAM, self->active_buffer->buf));
    }
#endif

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->buffer_swapped, self, NULL);
#endif

    return CODE_SUCCESS;
}

code_t frame_buf_update(frame_buf_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->display != NULL, CODE_NULL_REF);

    if (self->dma != NULL) {
        if (self->dma->irq != NULL) {
            if (self->dma->on_finished.subscriber_count > 0) {
                warn("frame_buf_update: dma->irq is not NULL and on_finished appears to be subscribed. manual update may result in double event triggering");
            } else {
                warn("frame_buf_update: dma->irq is not NULL but on_finished appears to not be subscribed.");
            }
        }

        if (self->is_dma_writing) {
            if (dma_ch_busy(self->dma)) {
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
        return CODE_SUCCESS;
    }

    return CODE_NO_CHANGE;
}

code_t frame_buf_write_to_display(frame_buf_t *self, display_t *display) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(display != NULL, CODE_NULL_REF);
    code_t result = __frame_buf_lock(self, __frame_buf_current_index(self));

    if (result == CODE_RESOURCE_UNAVAILABLE || self->is_dma_writing) {
        // is_write_pending indicates that when the frame buffer is unlocked, it should immediately
        // begin another write to the display
        self->is_write_pending = true;
        return CODE_IN_PROGRESS;
    } else if (FAILURE) {
        return error(result, "frame_buf_write_to_display: unable to lock frame buffer");
    }

    return __frame_buf_write_to_display(self, display, __frame_buf_current_index(self));
}

static code_t __frame_buf_write_to_display(frame_buf_t *self, display_t *display, uint8_t buf_index) {
    if (!self->is_locked[buf_index]) {
        return error(CODE_INVALID_ACTION, "frame_buf_write_to_display: frame buffer[%i] is not locked", buf_index);
    }
    
    self->is_write_pending = false;

    if (self->buffers[1] != NULL) {
        try_fail(__frame_buf_swap_buffers(self));
    }

    code_t result = display->set_addr_win(display, 
        self->surface.rect.tl.x, 
        self->surface.rect.tl.y, 
        rect2_width(&self->surface.rect), 
        rect2_height(&self->surface.rect));
    
    if (SUCCESS) {
#if OS_CAPS(IO_DMA)
        if (self->dma != NULL) {
            // enable data mode
            self->is_dma_writing = true;
            display_bus_write_data(&display->bus, NULL, 0);
            result = dma_ch_start(self->dma);
        } else {
#endif
            result = display_bus_write_data(&display->bus, self->writer.data->buf, self->writer.data->size);
            __frame_buf_unlock(self, __frame_buf_current_index(self));

#if OS_CAPS(CORE_EVENTS)
            event_emit(&self->write_complete, self, NULL);
#endif
        }
#endif
#if OS_CAPS(IO_DMA)
    } else {
        return error(result, "failed to set address window");
    }

    return result;
}

#endif