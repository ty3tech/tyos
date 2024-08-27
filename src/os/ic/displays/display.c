#include "t3/ic/displays/display.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/gui/drawing.h"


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


static code_t __display_set_addr_win(display_t *self, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h) {
    // most displays have 8-bit address fields (since the resolution is <= 256), 
    // but for some reason a few (st7735) have 16-bit address fields. so, we need
    // to determine that here and adjust the address window command accordingly.
    divmodu32_result_t divmod = divmodu32(self->driver->addr_win_bitdepth, 8);

    uint8_t addr_bytes = divmod.quotient + (divmod.remainder ? 1 : 0);
    byte_t addr_args[addr_bytes * 4]; // enough space for x0, y0, x1, y1

    for (uint8_t i = 0; i < addr_bytes; i++) {
        addr_args[i] = (x0 >> (i * 8)) & 0xff;
        addr_args[i + addr_bytes] = (y0 >> (i * 8)) & 0xff;
        addr_args[i + (addr_bytes * 2)] = ((x0 + w) >> (i * 8)) & 0xff;
        addr_args[i + (addr_bytes * 3)] = ((y0 + h) >> (i * 8)) & 0xff;
    }
    // addr_args[0] = x0 >> divmod.quotient;
    // addr_args[1] = (x0 >> divmod.quotient) + (divmod.remainder ? 1 : 0);
    // addr_args[2] = y0 >> divmod.quotient;
    // addr_args[3] = (y0 >> divmod.quotient) + (divmod.remainder ? 1 : 0);
    
    // return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, 
    //     (byte_t[4]) { x0, x0 + self->win.xstart + (w - 1), y0, y0 + (h - 1) });

    return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, addr_args);

}

static code_t __display_reset(display_t *self) {
    return display_bus_reset(&self->bus);
}


static code_t __display_create_frame_buf(frame_buf_t *frame_buf, display_t *display) {
    return frame_buf_from_display(frame_buf, display);
}

void display_init_spi4(display_t *self, display_driver_t *driver, 
    spi_t *spi, io_pin_t *dc, io_pin_t *rst, display_init_params_t *params) {
    if (params == NULL) {
        display_init_params_t _params = {0};
        params = &_params;
    }

    params->bus_params.interface = DISPLAY_BUS_INTERFACE_SPI4;
    params->bus_params.impl = spi;

    if (params->bus_params.pins == NULL) {
        params->bus_params.pins = (io_pin_t*[DBUS_PINS_SPI4_COUNT]){0};
        params->bus_params.pins[DBUS_PINS_SPI4_CS] = spi->cs;
        params->bus_params.pins[DBUS_PINS_SPI4_DC] = dc;
        params->bus_params.pins[DBUS_PINS_SPI4_RST] = rst;
    }

    display_init(self, driver, params);
}

void display_init_i2c(display_t *self, display_driver_t *driver, 
    i2c_dev_t *i2c_dev, io_pin_t *rst, display_init_params_t *params) {
    if (params == NULL) {
        display_init_params_t _params = {0};
        params = &_params;
    }

    params->bus_params.interface = DISPLAY_BUS_INTERFACE_I2C;
    params->bus_params.impl = i2c_dev;

    if (rst != NULL) {
        if (params->bus_params.pins == NULL) {
            params->bus_params.pins = (io_pin_t*[DBUS_PINS_I2C_COUNT]){0};
            params->bus_params.pins[DBUS_PINS_RST] = rst;
        }
    }

    display_init(self, driver, params);
}

void display_init(display_t *self, display_driver_t *driver, display_init_params_t *params) {
    if (params == NULL) {
        display_init_params_t _params = {0};
        params = &_params;
    }
    
    self->driver = driver;
    self->impl = params->display_impl;

    self->can_rotate = __display_caps_false;
    self->can_scroll = __display_caps_false;
    self->can_set_backlight = __display_caps_false;
    self->set_backlight = NULL;
    self->set_rotation = NULL;

    self->create_frame_buf = __display_create_frame_buf;
    self->set_addr_win = __display_set_addr_win;
    self->reset = __display_reset;

    self->rotation = DISPLAY_ROTATION_0;

    self->width = driver->width;
    self->height = driver->height;

    if (driver->addr_win_bitdepth == 0) {
        // if this is not set default to 8-bit, this is the case for most displays 
        driver->addr_win_bitdepth = 8; 
    }

    self->win.colstart = 0;
    self->win.rowstart = 0;
    self->win.xstart = (driver->width - self->width) / 2;
    self->win.ystart = (driver->height - self->height) / 2;

    if (params != NULL) {
        if (params->create_frame_buf != NULL) {
            self->create_frame_buf = params->create_frame_buf;
        }
        if (params->set_rotation != NULL) {
            self->can_rotate = __display_caps_true;
            self->set_rotation = params->set_rotation;
        }
        if (params->set_backlight != NULL) {
            self->can_set_backlight = __display_caps_true;
            self->set_backlight = params->set_backlight;
        }
        if (params->resolution != NULL) {
            self->width = params->resolution->width;
            self->height = params->resolution->height;
        }
    }

    // TODO: set tl instead of using self->win.xstart/ystart?
    drawing_surface_init(&self->surface, (rect2_t) { 
        .tl = { 
            .x = 0, .y = 0 
        }, .br = { 
            .x = self->width, 
            .y = self->height 
        }}, self->driver->default_color_mode > COLOR_MODE_UNDEFINED ? 
            self->driver->default_color_mode : self->driver->supported_color_modes.modes[0], 
            display_draw_px, display_fill_rect);
    self->surface.impl = self;

    display_bus_init(&self->bus, driver, params == NULL ? NULL : &params->bus_params);
    self->reset(self);
    display_bus_run_seq(&self->bus, driver->init_seq, NULL);
}

// void display_init2(display_t *self, impl_t impl, display_dim_t width, display_dim_t height, 
//     color_modes_t supported_color_modes, color_mode_t default_color_mode,
//     display_bus_interface_t bus_interface, void *bus_impl, uint32_t max_speed_hz, io_pin_t *dc, io_pin_t *rst,
//     code_t (*set_addr_win)(struct __display *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h),
//     code_t (*create_frame_buf)(struct __frame_buf *frame_buf, struct __display *display)) {
//     self->width = width;
//     self->height = height;
//     self->supported_color_modes = supported_color_modes;
//     self->color_mode = default_color_mode;
//     self->bitdepth = color_mode_bitdepth(default_color_mode);
//     self->impl = impl;
//     self->set_rotation = NULL;
//     self->rotation = DISPLAY_ROTATION_0;

//     display_bus_init2(&self->bus, bus_interface, bus_impl, max_speed_hz, dc, rst);

//     // interface functions
//     // self->write_cmd = NULL;
//     // self->write_data = NULL;
//     self->set_addr_win = set_addr_win;
//     self->create_frame_buf = create_frame_buf ? create_frame_buf : __display_create_frame_buf;
    
//     self->can_rotate = __display_caps_false;
//     self->can_scroll = __display_caps_false;
//     self->can_set_backlight = __display_caps_false;
//     self->set_backlight = NULL;
//     self->set_rotation = NULL;

//     self->madctl = (display_madctl_t){0};

//     self->win.colstart = 0;
//     self->win.rowstart = 0;
//     self->win.xstart = 0;
//     self->win.ystart = 0;

//     drawing_surface_init(&self->surface, (rect2_t) { 
//         .tl = { 
//             .x = 0, .y = 0 
//         }, .br = { 
//             .x = width, 
//             .y = height 
//         }}, self->color_mode, display_draw_px, display_fill_rect);
//     self->surface.impl = self;
// }

void display_set_resolution() {

}

// drawing_surface_t *display_get_surface(display_t *self) {
//     return &self->surface;
// }


// display_madctl_t display_madctl(bool my, bool mx,  bool mv, bool ml, bool rgb, bool mh) {
//     return (display_madctl_t){
//         .my = my,
//         .mx = mx,
//         .mv = mv,
//         .ml = ml,
//         .rgb = rgb,
//         .mh = mh,
//     };
// }



static byte_t __px_buf[4] = {0,0,0,0};
static len_t __buf_len;
static len_t __px_cnt;
static len_t __bits_per_px;
static dim_t __total_px;
static pt1_t __px_offset;

code_t display_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color) {
    display_t *self = surface->impl;

    bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);

    // TODO: test bitdepth == 1
    if (bitdepth == 1) {
        // TODO: this makes big assumptions about the ram format of the display
        // currently this assumes "Vertical Addressimg Mode" in the way that it works
        // for the ssd1309. This may not be the case for all displays, and this will
        // need to be adjusted and a parameter will need to be set to indicate
        // the order of bits, i.e. COL_PAGE vs ROW_PAGE
        divmodu32_result_t divmod = divmodu32(y, 8);
        pt1_t buf_index = (x * (self->height / 8)) + divmod.quotient;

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
            
        self->set_addr_win(self, x, y, 1, 1);
        display_bus_write_data(&self->bus, __px_buf, __buf_len);
    }
    
    return CODE_SUCCESS;
}

code_t display_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    display_t *self = surface->impl;
    bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);

    self->set_addr_win(self, x, y, w, h);

    // display_bus_data_mode(&self->bus);
    // display_bus_select(&self->bus, true);

    // TODO: test bitdepth == 1
    if (bitdepth == 1) {
        // TODO: this makes big assumptions about the ram format of the display
        // currently this assumes "Vertical Addressimg Mode" in the way that it works
        // for the ssd1309. This may not be the case for all displays, and this will
        // need to be adjusted and a parameter will need to be set to indicate
        // the order of bits, i.e. COL_PAGE vs ROW_PAGE
        divmodu32_result_t divmod = divmodu32(y, 8);
        pt1_t ybyte_start = divmod.quotient;
        pt1_t ybit_start = divmod.remainder;
        divmod = divmodu32(y + (h - 1), 8);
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
            return error(CODE_ERROR, "failed to get color bytes for color %u in color_mode %u", color.color32, surface->color_mode);
        }
    }

    // display_bus_select(&self->bus, false);

    return CODE_SUCCESS;
}

void display_dispose(display_t *self) {
    
}