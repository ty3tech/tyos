#include "t3/ic/displays/display.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/gui/drawing.h"


#if OS_CAPS(IC_DISPLAYS)


static bool __display_caps_false(display_t *self) {
    return false;
}

static bool __display_caps_true(display_t *self) {
    return true;
}

const display_caps_t display_caps_false = __display_caps_false;
const display_caps_t display_caps_true = __display_caps_true;

typedef struct __display_state {
    code_t (*dispose)(display_t *display);
} display_state_t;

// returns the current orientation of the display, taking rotation/scaling/etc. into account
display_orientation_t display_get_orientation(display_t *display) {
    size2_t res = display_get_resolution(display);

    // TODO: add more possibilities? i.e. DISPLAY_ORIENTATION_SQUARE, DISPLAY_ORIENTATION_VERTICAL_FLIPPED, DISPLAY_ORIENTATION_HORIZONTAL_FLIPPED
    if (res.width >= res.height) {
        return DISPLAY_ORIENTATION_HORIZONTAL;
    } else {
        return DISPLAY_ORIENTATION_VERTICAL;
    }
}

// returns the native orientation of the display/driver ignoring any rotation/scaling/etc.
display_orientation_t display_get_native_orientation(display_t *display) {
    if (display->driver->width >= display->driver->height) {
        return DISPLAY_ORIENTATION_HORIZONTAL;
    } else {
        return DISPLAY_ORIENTATION_VERTICAL;
    }
}

static code_t __display_set_addr_win(display_t *self, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h) {
    // most displays have 8-bit address fields (since the resolution is <= 256), 
    // but for some reason a few (st7735) have 16-bit address fields. so, we need
    // to determine that here and adjust the address window command accordingly.
    if (w == 0 || h == 0) {
        return error(CODE_INVALID_PARAM, "width and height must be greater than 0, got w=%d, h=%d", w, h);
    }

    bitdepth_t bitdepth = color_mode_bitdepth(self->surface.color_mode);
    uint16_t col_end = x0 + (w - 1);
    uint16_t page_end;

    // TODO: this is super flimsy, but if it works need to make this more configurable based on 
    // ram write direction, etc.
    if (bitdepth < 8) {
        y0 /= (8 / bitdepth);
        page_end = y0 + ((h - 1) / (8 / bitdepth));
    } else {
        page_end = y0 + (h - 1);
    }

    size2_t res = display_get_resolution(self);
    
    if (display_get_orientation(self) == DISPLAY_ORIENTATION_HORIZONTAL) {
        if (col_end >= res.width || page_end >= res.height) {
            return error(CODE_OUT_OF_BOUNDS, "address window out of bounds: col_end=%d (res.width=%d), page_end=%d (res.height=%d)", 
                col_end, res.width, page_end, res.height);
        }
    } else {
        if (col_end >= res.height || page_end >= res.width) {
            return error(CODE_OUT_OF_BOUNDS, "address window out of bounds: col_end=%d (res.height=%d), page_end=%d (res.width=%d)", 
                col_end, res.height, page_end, res.width);
        }
    }

    // TODO: if the display has a different resolution than the driver, we need to adjust the
    // address window to match the display's resolution. it should generally be centered, but
    // this is not always the case. we need to determine the offset from the driver's resolution
    // to the display's resolution and adjust the address window accordingly.
    // if (self->width < self->driver->width || self->height < self->driver->height) {
    //     // display is smaller than driver, need to center the address window
        
    //     if (self->rotation % 2 == 0) {
    //         // display scan direction is normal, x = x, y = y
    //         x0 = (self->driver->width - self->width) / 2;
    //         y0 = (self->driver->height - self->height) / 2;
    //     } else {
    //         // display scan direction is flipped, x = y, y = x
    //         x0 = (self->driver->height - self->height) / 2;
    //         y0 = (self->driver->width - self->width) / 2;
    //     }
    // }

    pt2_t offset = display_get_win_offset(self);

    // TODO: this is a lot of extra work for edge cases... should we just do this when 
    // addr_win_bitdepth > 8?
    if (self->driver->addr_win_bitdepth > 8) {
        display_dim_t xstart = x0 + offset.x;
        display_dim_t ystart = y0 + offset.y;
        display_dim_t xend = x0 + offset.x + (w - 1);
        display_dim_t yend = y0 + offset.y + (h - 1);
        byte_t data[8] =  { 
            (xstart >> 8) & 0xff, xstart & 0xff, 
            (xend >> 8) & 0xff, xend & 0xff, 
            (ystart >> 8) & 0xff, ystart & 0xff,
            (yend >> 8) & 0xff, yend & 0xff };

        return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, data);

        // return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, 
        //     (byte_t[8]) { 0, x0 + self->win.xstart, 0, x0 + self->win.xstart + (w - 1), 
        //     0, y0 + self->win.ystart, 0, y0 + self->win.ystart + (h - 1) });
    } else {
        return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, 
            (byte_t[4]) { x0 + offset.x, (byte_t)col_end + offset.x, \
                y0 + offset.y, (byte_t)page_end + offset.y });
    }

    

    // divmodu32_result_t divmod = divmodu32(self->driver->addr_win_bitdepth, 8);

    // uint8_t addr_bytes = divmod.quotient + (divmod.remainder ? 1 : 0);
    // byte_t addr_args[addr_bytes * 4]; // enough space for x0, y0, x1, y1
    // byte_t shift = addr_bytes - 1;

    // for (uint8_t i = 0; i < addr_bytes; i++) {
    //     addr_args[i] = ((x0 + self->win.xstart) >> ((shift - i) * 8)) & 0xff;
    //     addr_args[i + addr_bytes] = ((x0 + self->win.xstart + w) >> ((shift - i) * 8)) & 0xff;
    //     addr_args[i + (addr_bytes * 2)] = ((y0 + self->win.ystart) >> ((shift - i) * 8)) & 0xff;
    //     addr_args[i + (addr_bytes * 3)] = ((y0 + self->win.ystart + h) >> ((shift - i) * 8)) & 0xff;
    // }

    // return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, addr_args);
}

code_t display_draw(display_t *self, rect2_t *area, byte_t *px_map) {
    drawing_surface_t *surface = &self->surface;
    slen_t bpp = color_mode_bytes_per_px(surface->color_mode);
    size2_t area_size = {
        .width = rect2_width(area),
        .height = rect2_height(area)
    };

    len_t total_bytes = (area_size.width * area_size.height) * bpp;

    try_fail_seq(
        __display_set_addr_win(self, area->tl.x, area->tl.y, area_size.width, area_size.height),
        display_bus_write_data(&self->bus, px_map, total_bytes)
    );

    return drawing_surface_async_draw_completed(&self->surface);
}

static code_t __display_surface_draw(drawing_surface_t *surface, rect2_t *area, byte_t *px_map) {
    validatec(surface != NULL && area != NULL && px_map != NULL, CODE_NULL_REF);

    display_t *self = surface->impl;
    validatec(self != NULL, CODE_NULL_REF);

    return display_draw(self, area, px_map);
}

static code_t __display_reset(display_t *self) {
    return display_bus_reset(&self->bus);
}

#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
static code_t __display_init_frame_buf(display_t *display, frame_buf_t *frame_buf, frame_buf_config_t *config) {
    return frame_buf_from_display(frame_buf, display, config);
}

static frame_buf_t *__display_create_frame_buf(display_t *display, frame_buf_config_t *config) {
    frame_buf_t *frame_buf = mem->alloc(sizeof(frame_buf_t));
    if (frame_buf == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc frame_buf_t");
        return NULL;
    }
    if_not_try(frame_buf_from_display(frame_buf, display, config)) {
        mem->free(frame_buf);
        error(CODE_ERROR, "failed to init frame_buf_t");
        return NULL;
    }
    return frame_buf;
}
#endif

code_t __display_get_serial_config_default(display_t *display, serial_config_t *out_config) {
    validatec(display != NULL && out_config != NULL, CODE_NULL_REF);

    return error(CODE_UNIMPLEMENTED, "display type: %s does not provide serial config, using defaults", debug_name_get(display->driver));
    // TODO: should we return defaults, or just NULL to force the caller to determine what to do?
    // *out_config = SERIAL_CONFIG();

    // return CODE_UNHANDLED;
}

#if OS_CAPS(IO_SPI)
code_t display_init_spi4(display_t *self, display_driver_t *driver, 
    spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, display_config_t *params) {
    if (params == NULL) {
        params = &DISPLAY_CONFIG();
    }
        
    params->bus_params.interface = DISPLAY_BUS_INTERFACE_SPI4;
    params->bus_params.impl = spi_slave;

    // if (params->bus_params.pins == NULL) {
        // params->bus_params.pins = (io_pin_t*[DBUS_PINS_SPI4_COUNT]){0};
        params->bus_params.pins[DBUS_PINS_SPI4_CS] = spi_slave->cs;
        params->bus_params.pins[DBUS_PINS_SPI4_DC] = dc;
        params->bus_params.pins[DBUS_PINS_SPI4_RST] = rst;
    // }

    return display_init(self, driver, params);
}
#endif

#if OS_CAPS(IO_I2C)
code_t display_init_i2c(display_t *self, display_driver_t *driver, 
    i2c_dev_t *i2c_dev, io_pin_t *rst, display_config_t *params) {
    if (params == NULL) {
        display_config_t tmp = DISPLAY_CONFIG();
        params = &tmp;
    }

    params->bus_params.interface = DISPLAY_BUS_INTERFACE_I2C;
    params->bus_params.impl = i2c_dev;

    if (rst != NULL) {
        if (params->bus_params.pins == NULL) {
            // params->bus_params.pins = (io_pin_t*[DBUS_PINS_I2C_COUNT]){0};
            params->bus_params.pins[DBUS_PINS_RST] = rst;
        }
    }

    return display_init(self, driver, params);
}
#endif

code_t display_init(display_t *self, display_driver_t *driver, display_config_t *params) {
    validate(driver != NULL);
    validate(driver->init_seq != NULL);

    if (params == NULL) {
        // not sure if there's any way to properly init a display without display_config?
        params = &DISPLAY_CONFIG();
    }

    self->driver = driver;
    self->impl = params->display_impl;

    // TODO: do we need all these "can" functions? or just require checking the function pointer for NULL?
    self->can_rotate = __display_caps_false;
    self->can_scroll = __display_caps_false;
    self->can_set_backlight = __display_caps_false;
    self->set_backlight = NULL;
    self->set_rotation = NULL;
    self->get_serial_config = __display_get_serial_config_default;

#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    self->create_frame_buf = __display_create_frame_buf;
    self->init_frame_buf = __display_init_frame_buf;
#endif
    self->set_addr_win = __display_set_addr_win;
    self->reset = __display_reset;

    self->impl = params->display_impl;
    // self->rotation = params->rotation;

    self->width = driver->width;
    self->height = driver->height;

    if (driver->addr_win_bitdepth == 0) {
        // if this is not set default to 8-bit, this is the case for most displays 
        driver->addr_win_bitdepth = 8; 
    }

    self->win.colstart = 0;
    self->win.rowstart = 0;
    // xstart/ystart indicate the offset of the actual display according to the 
    // native display driver resolution. e.g. if the driver has a native
    // resolution of 320x240 and the display is 160x120, the offsets would be
    // xstart = (320 - 160) / 2 = 80, ystart = (240 - 120) / 2 = 60
    // to center it within the driver display buffer
    self->win.xstart = (driver->width - self->width) / 2;
    self->win.ystart = (driver->height - self->height) / 2;

#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    if (params->create_frame_buf != NULL) {
        self->create_frame_buf = params->create_frame_buf;
    }
    if (params->init_frame_buf != NULL) {
        self->init_frame_buf = params->init_frame_buf;
    }
#endif
    if (params->set_rotation != NULL) {
        self->can_rotate = __display_caps_true;
        self->set_rotation = params->set_rotation;
    }
    if (params->set_backlight != NULL) {
        self->can_set_backlight = __display_caps_true;
        self->set_backlight = params->set_backlight;
    }
    self->set_color_mode = params->set_color_mode;
    if (params->resolution != NULL) {
        self->width = params->resolution->width;
        self->height = params->resolution->height;
    }
    if (params->get_serial_config != NULL) {
        self->get_serial_config = params->get_serial_config;
    }

    // TODO: set tl instead of using self->win.xstart/ystart?
    color_mode_t color_mode = params->color_mode;
    if (color_mode == COLOR_MODE_DEFAULT) {
        color_mode = driver->default_color_mode;
        if (color_mode == COLOR_MODE_DEFAULT) {
            if (self->driver->supported_color_modes.len > 0) {
                color_mode = driver->supported_color_modes.modes[0];
            } else {
                error(CODE_UNSUPPORTED, "no color modes supported by driver");
            }
        }
    }

    drawing_surface_config_t sf_cfg = DRAWING_SURFACE_CONFIG(
        .color_mode = color_mode,
        // .rotation = params->rotation,
        .alpha_compositing_op = ALPHA_COMPOSITING_NONE,
        .draw_px = display_draw_px,
        .draw_px_alpha = display_draw_px_alpha,
        .fill_rect = display_fill_rect,
        .draw = __display_surface_draw,
        .impl = self
    );

    rect2_t rect = {
        .tl = { .x = 0, .y = 0 },
        .br = { .x = self->width, .y = self->height }
    };

    try_fail(drawing_surface_init(&self->surface, DRAWING_SURFACE_TYPE_DISPLAY, &rect, &sf_cfg));

    try_fail(display_bus_init(&self->bus, driver, &params->bus_params));
    self->reset(self);

    byte_t *init_args = NULL;
    bool free_init_args = false;

    // get init args as close to the init call as possible in case
    // something affects the outcome of them earlier in the function
    if (params->get_init_args != NULL) {
        byte_t init_args_data[DISPLAY_INIT_ARGS_LEN];
        init_args = params->get_init_args(self, init_args_data);
        if (init_args != init_args_data) {
            free_init_args = true;
        }
    }

    if (init_args == NULL) {
        init_args = params->init_args;
    }
    
    if (driver->init_seq != NULL) {
        info("running init sequence for display: %s", debug_name_get(driver));
        display_bus_run_seq(&self->bus, driver->init_seq, init_args);
    } else {
        warn("no init sequence for display: %s", debug_name_get(driver));
    }

    // run these after the init sequence so that the display is in a known state
    if (self->set_color_mode != NULL) {
        self->set_color_mode(self, color_mode);
    }
    if (params->rotation != DRAWING_SURFACE_ROTATION_0) {
        if (self->set_rotation != NULL) {
            try(self->set_rotation(self, params->rotation));
        }

        if (self->surface.rotation != params->rotation) {
            drawing_surface_rotate(&self->surface, params->rotation);
        }
    }

    if (init_args != NULL && free_init_args) {
        mem->try_free(init_args);
        init_args = NULL;
    }

    return CODE_SUCCESS;
}

pt2_t display_get_win_offset(display_t *self) {
    switch (self->surface.rotation) {
        case DRAWING_SURFACE_ROTATION_0:
        case DRAWING_SURFACE_ROTATION_180:
            return (pt2_t){ .x = self->win.xstart, .y = self->win.ystart };
        case DRAWING_SURFACE_ROTATION_90:
        case DRAWING_SURFACE_ROTATION_270:
            return (pt2_t){ .x = self->win.ystart, .y = self->win.xstart };
        default:
            error(CODE_INVALID_OPTION, "display_get_win_offset: invalid rotation: %d", self->surface.rotation);
            return (pt2_t){ .x = self->win.xstart, .y = self->win.ystart };
    }
}

void display_set_resolution() {
    // TODO: support this at runtime?
}

static byte_t __px_buf[4] = {0,0,0,0};
static len_t __buf_len;
static len_t __px_cnt;
static len_t __bits_per_px;
static dim_t __total_px;
// static pt1_t __px_offset;

code_t display_draw_px_alpha(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color, uint8_t alpha) {
    display_t *self = surface->impl;

    // TODO: any way to support alpha blending? would need a display driver with read enabled...
    bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);

    self->set_addr_win(self, x, y, 1, 1);

    // TODO: test bitdepth == 1
    if (bitdepth == 1) {
        // TODO: this makes big assumptions about the ram format of the display
        // currently this assumes "Vertical Addressimg Mode" in the way that it works
        // for the ssd1309. This may not be the case for all displays, and this will
        // need to be adjusted and a parameter will need to be set to indicate
        // the order of bits, i.e. COL_PAGE vs ROW_PAGE
        divmodu32_result_t divmod = divmodu32(y, 8);
        // pt1_t buf_index = (x * (self->height / 8)) + divmod.quotient;

        // TODO: SPI ssd1309 driver doesn't support read, so we have no way
        // to know the color data here...
        // start with the current data in the frame buffer to blend in the new color
        // px_data = self->writer.data->buf[buf_index];
        // byte_t px_data = self->writer.data->buf[buf_index];
        byte_t px_data = 0;

        if (color_meets_mono_threshold(color)) {
            px_data |= (0x01 << divmod.remainder);
        } else {
            px_data &= ~(0x01 << divmod.remainder);
        }

        display_bus_write_data(&self->bus, &px_data, 1);
    } else if (bitdepth < 8) {
        // TODO: COLOR_MODE_GRAY111
    } else {
        __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);
            
        display_bus_write_data(&self->bus, __px_buf, __buf_len);
    }
    
    return CODE_SUCCESS;
}

code_t display_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    return display_draw_px_alpha(surface, x, y, color, 255);
}

code_t display_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    display_t *self = surface->impl;
    bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);
    __total_px = w * h;

    self->set_addr_win(self, x, y, w, h);

    // display_bus_data_mode(&self->bus);
    // display_bus_select(&self->bus, true);

    // TODO: test bitdepth == 1
    if (bitdepth == 1) {
        bool is_color = color_meets_mono_threshold(color);

        if (w == self->width && h == self->height) {
            byte_t px_data[__total_px / 8];
            memset(px_data, is_color ? 0xff : 0x00, sizeof(px_data));

            display_bus_write_data(&self->bus, px_data, sizeof(px_data));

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

        pt1_t bx, by;
        // pt1_t buf_index, y_start_index, x_start_index;

        for (bx = x; bx < (x + w); bx++) {
            for (by = ybyte_start; by <= ybyte_end; by++) {
                // buf_index = (bx * (self->height / 8)) + by;

                bit_start = by == ybyte_start ? ybit_start : 0;
                bit_end = by == ybyte_end ? ybit_end : 8;

                // TODO: SPI ssd1309 driver doesn't support read, so we have no way
                // to know the color data here...
                // start with the current data in the frame buffer to blend in the new color
                // px_data = self->writer.data->buf[buf_index];

                px_data = 0;

                for (bit = bit_start; bit < bit_end; bit++) {
                    if (is_color) {
                        px_data |= (0x01 << bit);
                    } else {
                        px_data &= ~(0x01 << bit);
                    }
                }
                
                // write the new color data back to the frame buffer
                display_bus_write_data(&self->bus, &px_data, 1);
            }
        }
    } else {
        __buf_len = color_get_bytes(&color, surface->color_mode, &__px_cnt, &__bits_per_px, __px_buf);



        // bitdepth_t bitdepth = color_mode_bit_depth(&surface->color_mode);
        
        // if (bitdepth == 0) {
        //     return; // CODE_INVALID_COLOR_MODE;
        // } else if (bitdepth < 8) {
        //     // more than one px per byte

        // } else {
        //     if (bitdepth % 8) {
        //         // pixels do not fit evenly into bytes. they must be packed across multiple,
        //         // or the last byte must be padded with zeros
        //     } else {
        //         // pixels fit evenly into bytes
        //     }
        // }

        // __total_px = w * h;
        // __px_offset = 0;
        // memset(__px_buf, 0, 4);

        // // TODO: start/end offset?
        
        // while (__px_offset < __total_px) {
        //     __buf_len = color_pack_bytes(&color, surface->color_mode, __total_px, 0, 
        //         &__px_offset, __px_buf);
        //     display_bus_write_data(&self->bus, __px_buf, __buf_len);
        // }




        if (__px_cnt > 1) {
            // some color modes (RGB444) split pixels across bytes, so half of the px is in one bytes,
            // and the other half is in the next meaning we need to make sure we aren't writing too many
            // pxs when writing this type of px data.
            // ex. odd-numbered lengths, fill_rect 23x17 would end up filling 24x18 if we don't stop 
            // writing the px data halfway through it
            // TODO: 
        } else if (__px_cnt == 1) {
            // color modes with 1 px per payload can simply write the number of times requested
            // by the drawing shape/area
            for (y = h; y > 0; y--) {
                for (x = w; x > 0; x--) {
                    display_bus_write_data(&self->bus, __px_buf, __buf_len);
                }
            }
        } else {
            return error(CODE_ERROR, "failed to get color bytes for color %u in color_mode %u", color, surface->color_mode);
        }
    }

    // display_bus_select(&self->bus, false);

    return CODE_SUCCESS;
}

size2_t display_get_resolution(display_t *self) {
    return drawing_surface_get_dimensions(&self->surface, true);
}

size2_t display_get_native_resolution(display_t *self) {
    return (size2_t) {
        .width = self->driver->width,
        .height = self->driver->height
    };
}

bounds2_t display_get_bounds(display_t *self) {
    return (bounds2_t) {
        .pos = { .x = 0, .y = 0 },
        .size = display_get_resolution(self),
        .anchor = ANCHOR_TOP_LEFT
    };
}

code_t display_reset(display_t *display, bool hard_reset) {
    // TODO: differentiate hard vs soft reset, see if most displays support both?
    code_t result = CODE_UNHANDLED;
    if (display->reset != NULL) {
        result = display->reset(display);
    } else if (display->driver->reset_seq != NULL) {
        result = display_bus_run_seq(&display->bus, display->driver->reset_seq, NULL);
    }

    return result;
}

code_t display_reinit(display_t *self, byte_t *init_args) {
    return display_bus_run_seq(&self->bus, self->driver->init_seq, init_args);
}

void display_dispose(display_t *self) {
    // TODO: display_dispose
}

#endif