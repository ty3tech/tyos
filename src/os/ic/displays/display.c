#include "t3/ic/displays/display.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/gui/drawing.h"
#include "t3/io/board.h"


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
    uint16_t row_end;

    // TODO: this is super flimsy, but if it works need to make this more configurable based on 
    // ram write direction, etc.

    // TODO: does addressing mode really affect this? or only memory remaps?
    display_addressing_mode_t addr_mode = display_get_addressing_mode(self);

    if (bitdepth < 8) {
        y0 /= (8 / bitdepth);
        row_end = y0 + (((h / (8 / bitdepth))) - 1);
    } else {
        row_end = y0 + (h - 1);
    }

    size2_t res = display_get_resolution(self);
    
    if (addr_mode == DISPLAY_ADDRESSING_MODE_HORIZONTAL) {
    // if (display_get_orientation(self) == DISPLAY_ORIENTATION_HORIZONTAL) {
        if (col_end >= res.width || row_end >= res.height) {
            return error(CODE_OUT_OF_BOUNDS, "address window out of bounds: col_end=%d (res.width=%d), row_end=%d (res.height=%d)", 
                col_end, res.width, row_end, res.height);
        }
    } else {
        if (col_end >= res.height || row_end >= res.width) {
            return error(CODE_OUT_OF_BOUNDS, "address window out of bounds: col_end=%d (res.height=%d), row_end=%d (res.width=%d)", 
                col_end, res.height, row_end, res.width);
        }
    }

    pt2_t offset = display_get_win_offset(self);

    // TODO: this check assumes 16-bit addressing if not 8... should we generalize it for other bitdepths?
    if (self->driver->addr_win_bitdepth > 8) {
        display_dim_t xstart = x0 + offset.x;
        display_dim_t ystart = y0 + offset.y;
        display_dim_t xend = x0 + offset.x + (w - 1);
        display_dim_t yend = y0 + offset.y + (h - 1);
        byte_t data[8];

        if (self->driver->serial_config.byteorder == BYTE_ORDER_LSB) {
            data[0] = xstart & 0xff;
            data[1] = (xstart >> 8) & 0xff;
            data[2] = xend & 0xff;
            data[3] = (xend >> 8) & 0xff;
            data[4] = ystart & 0xff;
            data[5] = (ystart >> 8) & 0xff;
            data[6] = yend & 0xff;
            data[7] = (yend >> 8) & 0xff;
        } else {
            data[0] = (xstart >> 8) & 0xff;
            data[1] = xstart & 0xff;
            data[2] = (xend >> 8) & 0xff;
            data[3] = xend & 0xff;
            data[4] = (ystart >> 8) & 0xff;
            data[5] = ystart & 0xff;
            data[6] = (yend >> 8) & 0xff;
            data[7] = yend & 0xff;
        }

        return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, data);
    } else {
        return display_bus_run_seq(&self->bus, self->driver->set_addr_win_seq, 
            (byte_t[4]) { x0 + offset.x, (byte_t)col_end + offset.x, \
                y0 + offset.y, (byte_t)row_end + offset.y });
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
    frame_buf_t *frame_buf = MALLOC(sizeof(frame_buf_t));
    if (frame_buf == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc frame_buf_t");
        return NULL;
    }
    if (display->init_frame_buf != NULL) {
        if_not_try(display->init_frame_buf(display, frame_buf, config)) {
            FREE(frame_buf);
            error(CODE_ERROR, "failed to init frame_buf_t");
            return NULL;
        }
        return frame_buf;
    } else {
        if_not_try(frame_buf_from_display(frame_buf, display, config)) {
            FREE(frame_buf);
            error(CODE_ERROR, "failed to init frame_buf_t");
            return NULL;
        }
    }
    return frame_buf;
}

static size_t __display_calc_frame_buf_size(display_t *display) {
    if (display == NULL) {
        error(CODE_NULL_REF, "display is NULL");
        return 0;
    }
    validatec(display != NULL, CODE_NULL_REF);

    size_t width = display->width;
    size_t height = display->height;
    size_t bpp = color_mode_bytes_per_px(display->surface.color_mode);

    return width * height * bpp;
}

static memblock_t __display_alloc_frame_buf_bytes(display_t *display) {
    if (display == NULL) {
        error(CODE_NULL_REF, "display is NULL");
        return MEMBLOCK_NULL;
    }

    size_t buf_size;
    if (display->calc_frame_buf_size != NULL) {
        buf_size = display->calc_frame_buf_size(display);
    } else {
        buf_size = __display_calc_frame_buf_size(display);
    }

    if (buf_size == 0) {
        error(CODE_INVALID_STATE, "display frame buffer size is 0");
        return MEMBLOCK_NULL;
    }

    memblock_t mb = MEMBLOCK_ALLOC(buf_size);
    if (MEMBLOCK_IS_EMPTY(mb)) {
        error(CODE_ALLOC_FAIL, "failed to alloc bytes_t for frame buffer");
    }

    return mb;
}

#endif

code_t __display_get_serial_config_default(display_t *display, serial_config_t *out_config) {
    validatec(display != NULL && out_config != NULL, CODE_NULL_REF);

    return error(CODE_UNIMPLEMENTED, "display type: %s does not provide serial config, using defaults", debug_name_get(display->driver));
    // TODO: should we return defaults, or just NULL to force the caller to determine what to do?
    // *out_config = SERIAL_CONFIG();

    // return CODE_UNHANDLED;
}

//**** BACKLIGHT ****//
// The backlight pin belongs to the module, not the controller, so it is handled here for
// every driver. See display_backlight_config_t.

static bool __display_backlight_active_high(display_backlight_t *bl) {
    return bl->active_mode == IO_PIN_ACTIVE_HIGH;
}

// claims the pin as a plain output with the light off, then moves it to a PWM output if
// one was asked for and is free. a PWM that can't be set up is not an error: the light
// still works, as on/off only.
static code_t __display_backlight_init(display_t *self, display_backlight_config_t *config) {
    display_backlight_t *bl = &self->backlight;
    *bl = (display_backlight_t){
        .pin = config->pin,
        .active_mode = config->active_mode,
        .level = 0.0f,
    };

    if (bl->pin == NULL) {
        return CODE_SUCCESS;
    }

    bool active_high = __display_backlight_active_high(bl);
    if (io_pin_config_out(bl->pin, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, active_high, !active_high) == NULL) {
        bl->pin = NULL;
        return error(CODE_INVALID_STATE, "backlight pin can't be used as an output");
    }

#if DISPLAY_BACKLIGHT_PWM
    if (config->use_pwm) {
        board_t *board = board_get_local();
        pwmout_t *pwm = NULL;
        if_try(board_claim_available_pwmout(board, &pwm)) {
            pwmout_config_t pwm_cfg = PWMOUT_CONFIG(
                .pin = bl->pin,
                // off, whichever way round the pin is
                .duty = active_high ? 0.0f : 1.0f,
                .frequency = _OR_(config->pwm_frequency, CFG_IC_DISPLAYS_BACKLIGHT_PWM_HZ),
                .variable_frequency = false,
            );
            pwmout_result_t pwm_result = PWMOUT_OK;
            if_try(pwmout_configure(pwm, &pwm_cfg, &pwm_result)) {
                bl->pwm = pwm;
            } else {
                warn("backlight: PWM setup failed (pwmout_result %i), using the pin as on/off", pwm_result);
                try(hw_claims_release(&board->pwm.claims, pwm->inst_num));
                io_pin_config_out(bl->pin, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, active_high, !active_high);
            }
        } else {
            warn("backlight: no PWM output available, using the pin as on/off");
        }
    }
#endif

    return CODE_SUCCESS;
}

// the set_backlight used when the driver doesn't supply its own
static code_t __display_set_backlight(display_t *self, float level) {
    display_backlight_t *bl = &self->backlight;
    if (bl->pin == NULL) {
        return error(CODE_RESOURCE_UNAVAILABLE, "display %s has no backlight pin", debug_name_get(self->driver));
    }

    level = clampf(level, 0.0f, 1.0f);

#if DISPLAY_BACKLIGHT_PWM
    if (bl->pwm != NULL) {
        try_fail(pwmout_set_duty_cycle(bl->pwm, __display_backlight_active_high(bl) ? level : 1.0f - level));
        bl->level = level;
        return CODE_SUCCESS;
    }
#endif

    // plain GPIO: on or off only. the pin was configured with its active level, so
    // io_pin_set_active takes care of the polarity.
    io_pin_set_active(bl->pin, level > 0.0f);
    bl->level = level > 0.0f ? 1.0f : 0.0f;
    return CODE_SUCCESS;
}

code_t display_set_backlight(display_t *self, float brightness) {
    validate_not_null(self);
    if (self->set_backlight == NULL) {
        return error(CODE_UNSUPPORTED, "display %s has no backlight control", debug_name_get(self->driver));
    }
    return self->set_backlight(self, brightness);
}

//**** INVERSION ****//

code_t display_set_inversion(display_t *self, display_inversion_t inversion) {
    validate_not_null(self);

    if (inversion != DISPLAY_INVERSION_DEFAULT) {
        display_bus_seq_t seq = inversion == DISPLAY_INVERSION_ON ?
            self->driver->invert_on_seq : self->driver->invert_off_seq;
        if (seq == NULL) {
            return error(CODE_UNSUPPORTED, "display driver %s has no inversion sequences", debug_name_get(self->driver));
        }
        try_fail(display_bus_run_seq(&self->bus, seq, NULL));
    }

    self->inversion = inversion;
    return CODE_SUCCESS;
}

#if OS_CAPS(IO_SPI)
code_t display_init_spi4(display_t *self, display_driver_t *driver,
    spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, display_config_t *params) {
    validate_not_null(self, driver, spi_slave, spi_slave->bus, dc, rst);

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
    i2c_slave_t *i2c_slave, io_pin_t *rst, display_config_t *params) {
    validate_not_null(self, driver, i2c_slave, i2c_slave->bus);

    // declared out here: params points at it for the rest of the function
    display_config_t default_params = DISPLAY_CONFIG();
    if (params == NULL) {
        params = &default_params;
    }

    params->bus_params.interface = DISPLAY_BUS_INTERFACE_I2C;
    params->bus_params.impl = i2c_slave;

    // most I2C display modules have no reset pin. a caller that has one passes it here,
    // or sets params->bus_params.pins[DBUS_PINS_RST] itself.
    if (rst != NULL) {
        params->bus_params.pins[DBUS_PINS_RST] = rst;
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
    self->set_backlight = _OR_(params->set_backlight, NULL);;
    self->inversion = params->inversion;
    self->set_rotation = _OR_(params->set_rotation, NULL);
    self->get_serial_config = _OR_(params->get_serial_config, __display_get_serial_config_default);
    self->set_color_mode = _OR_(params->set_color_mode, NULL);
    self->addressing_mode = _OR_(params->addressing_mode, driver->default_addressing_mode);

    if (self->addressing_mode == DISPLAY_ADDRESSING_MODE_DEFAULT) {
        self->addressing_mode = driver->default_addressing_mode;

        if (self->addressing_mode == DISPLAY_ADDRESSING_MODE_DEFAULT) {
            error(CODE_UNSUPPORTED, "display addressing mode could not be determined from params or driver defaults, defaulting to HORIZONTAL");
            self->addressing_mode = DISPLAY_ADDRESSING_MODE_HORIZONTAL;
        }
    }

    self->set_addr_win = __display_set_addr_win;
    self->reset = __display_reset;

    self->impl = params->display_impl;

    if (params->resolution != NULL) {
        self->width = params->resolution->width;
        self->height = params->resolution->height;
    } else {
        self->width = driver->width;
        self->height = driver->height;
    }

    if (driver->addr_win_bitdepth == 0) {
        // if this is not set default to 8-bit, this is the case for most displays 
        driver->addr_win_bitdepth = 8; 
    }

#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    self->create_frame_buf = _OR_(params->create_frame_buf, __display_create_frame_buf);
    self->init_frame_buf = _OR_(params->init_frame_buf, __display_init_frame_buf);
    self->calc_frame_buf_size = _OR_(params->calc_frame_buf_size, __display_calc_frame_buf_size);
    self->alloc_frame_buf_bytes = _OR_(params->alloc_frame_buf_bytes, __display_alloc_frame_buf_bytes);
#endif

    // the light is off from here until the display has been set up, so that whatever is
    // in the controller's RAM at power-up isn't shown
    try_fail(__display_backlight_init(self, &params->backlight));
    if (self->set_backlight == NULL && self->backlight.pin != NULL) {
        self->set_backlight = __display_set_backlight;
    }

    if (self->set_rotation != NULL) {
        self->can_rotate = __display_caps_true;
    }
    if (self->set_backlight != NULL) {
        self->can_set_backlight = __display_caps_true;
    }
    
    // xstart/ystart indicate the offset of the actual display according to the 
    // native display driver resolution. e.g. if the driver has a native
    // resolution of 320x240 and the display is 160x120, the offsets would be
    // xstart = (320 - 160) / 2 = 80, ystart = (240 - 120) / 2 = 60
    // to center it within the driver display buffer 
    if (params->win != NULL) {
        // user can specify a custom display window if needed
        self->win = *params->win;
    } else {
        self->win.colstart = 0;
        self->win.rowstart = 0;
        // by default, center the display within the driver buffer
        self->win.xstart = (driver->width - self->width) / 2;
        self->win.ystart = (driver->height - self->height) / 2;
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

    // TODO: there are many display properties that are doubled in drawing surface, 
    // such as size, rotation, color mode, etc... should these live only in drawing surface?
    drawing_surface_config_t sf_cfg = DRAWING_SURFACE_CONFIG(
        .color_mode = color_mode,
        .alpha_compositing_op = ALPHA_COMPOSITING_NONE,
        .draw_px = display_draw_px,
        .draw_px_alpha = display_draw_px_alpha,
        .fill_rect = display_fill_rect,
        .draw = __display_surface_draw,
        .impl = self
    );

    // TODO: should drawing surface take display window offset into account? Or should it always be relative to the display window?
    rect2_t rect = {
        .tl = { .x = 0, .y = 0 },
        .br = { .x = self->width, .y = self->height }
    };

    try_fail(drawing_surface_init(&self->surface, DRAWING_SURFACE_TYPE_DISPLAY, &rect, &sf_cfg));
    try_fail(display_bus_init(&self->bus, driver, &params->bus_params));

    code_t result = CODE_SUCCESS;
    byte_t *init_args = NULL;

    // get init args as close to the init call as possible in case
    // something affects the outcome of them earlier in the function
    if_one(params->get_init_args != NULL, driver->get_init_args != NULL) {
        byte_t _[DISPLAY_INIT_ARGS_LEN] = {0};
        init_args = _;
        try_fail(_OR_(params->get_init_args, driver->get_init_args)(self, init_args));
    }

    try_fail(display_reinit(self, init_args));
    
    // run these after the init sequence so that the display is in a known state
    if (self->set_color_mode != NULL) {
        try_fail(self->set_color_mode(self, color_mode));
    }
    if (params->rotation != DRAWING_SURFACE_ROTATION_0) {
        try_fail(display_set_rotation(self, params->rotation));
    }

    // last, so the light comes on over a display that is fully set up. a driver that
    // supplies its own set_backlight is left to pick its own starting level.
    if (self->set_backlight == __display_set_backlight) {
        try_fail(__display_set_backlight(self, params->backlight.level));
    }

    return CODE_SUCCESS;
}

pt2_t display_get_win_offset(display_t *self) {
    //if the display has a different resolution than the driver, we need to adjust the
    // address window to match the display's resolution. it should generally be centered, but
    // this is not always the case. we need to determine the offset from the driver's resolution
    // to the display's resolution and adjust the address window accordingly.

    // TODO: this is assuming any window offset is symmetric for all rotations. Not all displays
    // may be offset to center, so rotations should recalculate this based off of native orientation.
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

code_t display_set_addr_win(display_t *self, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h) {
    validate_not_null(self);
    if (self->set_addr_win != NULL) {
        return self->set_addr_win(self, x0, y0, w, h);
    } else {
        return __display_set_addr_win(self, x0, y0, w, h);
    }
}

static byte_t __px_buf[4] = {0,0,0,0};
static len_t __buf_len;
static len_t __px_cnt;
static slen_t __bits_per_px;
static dim_t __total_px;
// static pt1_t __px_offset;


static code_t __display_alloc_px_data(display_t *self, dim_t w, dim_t h, byte_t **px_data, byte_t **px_data_start) {
    if (self->driver->calc_px_buf_size != NULL) {
        __total_px = self->driver->calc_px_buf_size(self, (size2_t){ .width = w, .height = h });
    } else {
        int8_t bpp = color_mode_bytes_per_px(self->surface.color_mode);
        if (bpp == 0) {
            return error(CODE_INVALID_STATE, "invalid color mode for display");
        }
        if (bpp < 0) {
            // negative bpp indicates bits per pixel instead of bytes per pixel
            __total_px = (w * h) / (-bpp);
        } else {
            __total_px = (w * h) * bpp;
        }
    }

    if (__total_px <= CFG_IC_DISPLAYS_PX_BUF_MAX_STACK_SIZE) {
        return CODE_UNHANDLED;
    }

    if (self->driver->alloc_px_buf != NULL) {
        *px_data = self->driver->alloc_px_buf(self, __total_px);
    }

    if (*px_data == NULL) {
        *px_data = MALLOC(__total_px);
        validate_alloc(px_data);
    }

    return CODE_SUCCESS;
}

// we use a macro here to allow for stack allocation of the pixel buffer and use
// of local variables for tracking allocation state
#define __DISPLAY_BEGIN_WRITE() \
    byte_t *px_data = NULL; \
    byte_t *px_data_start = NULL; \
    bool is_allocd = false; \
    try_fail(__display_alloc_px_data(self, w, h, &px_data, &px_data_start)); \
    is_allocd = px_data != NULL; \
    if (px_data == NULL) { \
        if (CFG_IC_DISPLAYS_PX_BUF_ALWAYS_ALLOC) { \
            px_data = MALLOC0(__total_px); \
            is_allocd = px_data != NULL; \
        } else { \
            byte_t tmp[__total_px]; \
            px_data = tmp; \
        } \
    } \
    if (px_data == NULL) { \
        return error(CODE_ALLOC_FAIL, "failed to alloc px_data for fill_rect"); \
    } else { \
        if (self->driver->init_px_buf != NULL) { \
            px_data_start = self->driver->init_px_buf(self, px_data, __total_px); \
        } else { \
            px_data_start = px_data; \
        } \
    }

#define __DISPLAY_END_WRITE() \
    code_t result = display_bus_write_data(&self->bus, px_data, __total_px); \
    if (is_allocd) { \
        TRY_FREE(px_data); \
        px_data = NULL; \
    } \
    return result;

code_t display_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color) {
    display_t *self = surface->impl;
    bitdepth_t bitdepth = color_mode_bitdepth(surface->color_mode);

    self->set_addr_win(self, x, y, w, h);

    // display_bus_data_mode(&self->bus);
    // display_bus_select(&self->bus, true);

    if (bitdepth == 1) {
        bool is_color = color_meets_mono_threshold(color);

        if (w == self->width && h == self->height) {
            // special case logic for filling the entire screen, since this is a common
            // operation and we can optimize it better than the general case

            __DISPLAY_BEGIN_WRITE();
            
            // if (self->driver->calc_px_buf_size != NULL) {
            //     __total_px = self->driver->calc_px_buf_size(self, (size2_t){ .width = w, .height = h });
            // } else {
            //     __total_px = (w * h) / 8;
            // }

            // byte_t *px_data = NULL;
            // byte_t *px_data_start = NULL;
            // bool is_allocd = false;
            // // this has the potential to be a large allocation on the stack, but
            // // it's the simplest way to do this for now. if this is a problem in the
            // // future we can allocate a smaller buffer and write it multiple times
            // // or malloc and free it, but both are more complex and slower.
            // if (self->driver->alloc_px_buf != NULL) {
            //     px_data = self->driver->alloc_px_buf(self, __total_px);
            //     is_allocd = px_data != NULL;
            // }

            // if (px_data == NULL) {
            //     if (__total_px > CFG_IC_DISPLAYS_PX_BUF_MAX_STACK_SIZE) {
            //         px_data = MALLOC(__total_px);
            //         validate_alloc(px_data);
            //         is_allocd = true;
            //     } else {
            //         byte_t tmp[__total_px];
            //         px_data = tmp;
            //     }
            // }

            // if (px_data == NULL) {
            //     return error(CODE_ALLOC_FAIL, "failed to alloc px_data for fill_rect");
            // } else {
            //     if (self->driver->init_px_buf != NULL) {
            //         px_data_start = self->driver->init_px_buf(self, px_data, __total_px);
            //     } else {
            //         px_data_start = px_data;
            //     }
            // }

            memset(px_data_start, is_color ? 0xff : 0x00, __total_px);

            // code_t result = display_bus_write_data(&self->bus, px_data, __total_px);

            __DISPLAY_END_WRITE();
        } else {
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

            pt1_t bit = 0, bit_start = 0, bit_end = 0;

            byte_t px = 0;
            pt1_t bx, by;

            __DISPLAY_BEGIN_WRITE();
            // byte_t *px_data = NULL; \
            // byte_t *px_data_start = NULL; \
            // bool is_allocd = false; \
            // try_fail(__display_alloc_px_data(self, w, h, &px_data, &px_data_start)); \
            // is_allocd = px_data != NULL; \
            // if (px_data == NULL) { \
            //     byte_t tmp[__total_px]; \
            //     px_data = tmp; \
            // } \
            // if (px_data == NULL) { \
            //     return error(CODE_ALLOC_FAIL, "failed to alloc px_data for fill_rect"); \
            // } else { \
            //     if (self->driver->init_px_buf != NULL) { \
            //         px_data_start = self->driver->init_px_buf(self, px_data, __total_px); \
            //     } else { \
            //         px_data_start = px_data; \
            //     } \
            // }
            
            // byte_t *px = px_data_start;
            // pt1_t buf_index, y_start_index, x_start_index;

            for (bx = x; bx < (x + w); bx++) {
                for (by = ybyte_start; by <= ybyte_end; by++) {
                    // buf_index = (bx * (self->height / 8)) + by;
                    // px = &px_data_start[buf_index];

                    bit_start = by == ybyte_start ? ybit_start : 0;
                    bit_end = by == ybyte_end ? ybit_end : 8;

                    // TODO: SPI ssd1309 driver doesn't support read, so we have no way
                    // to know the color data here...
                    // start with the current data in the frame buffer to blend in the new color
                    // px_data = px_data_start[buf_index];

                    // px_data = 0;

                    for (bit = bit_start; bit < bit_end; bit++) {
                        if (is_color) {
                            px |= (0x01 << bit);
                        } else {
                            px &= ~(0x01 << bit);
                        }
                    }

                    *px_data_start = px;
                    px_data_start++;
                }
            }

            // if (px_data == px_data_start) {
            //     return error(CODE_INVALID_STATE, "no pixel data written for fill_rect");
            // }


            // code_t result = display_bus_write_data(&self->bus, px_data, __total_px);

            // BUG: for some reason, this code path does not work with a stack allocated px_data
            // everything works fine up to this point, but the display_bus_write_data call
            // does not recieve the correct data.
            // mallocing the px_data works fine...
            // the code path above (filling the entire screen) works fine with stack allocation....
            // need to investigate further....
            __DISPLAY_END_WRITE();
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
        // byte_t px_data = 0;

        dim_t w = 1, h = 1;
        __DISPLAY_BEGIN_WRITE();

        if (color_meets_mono_threshold(color)) {
            *px_data_start |= (0x01 << divmod.remainder);
        } else {
            *px_data_start &= ~(0x01 << divmod.remainder);
        }

        __DISPLAY_END_WRITE();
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

drawing_surface_t *display_get_surface(display_t *self) {
    if (self == NULL) {
        return NULL;
    }
    return &self->surface;
}

color_mode_t display_get_color_mode(display_t *self) {
    if (self->surface.color_mode == COLOR_MODE_DEFAULT) {
        return self->driver->default_color_mode;
    } else {
        return self->surface.color_mode;
    }
}

code_t display_set_color_mode(display_t *self, color_mode_t color_mode) {
    if (self->set_color_mode != NULL) {
        return self->set_color_mode(self, color_mode);
    } else {
        if (color_mode == self->surface.color_mode) {
            return CODE_NO_CHANGE;
        } else if (color_mode == COLOR_MODE_DEFAULT) {
            // don't actually look up the default color mode, just set it as default
            // so that when 'get' is called it will return the correct value
            // so we can differentiate between explicitly set color modes and default
            self->surface.color_mode = color_mode;
            return CODE_SUCCESS;
        } else {
            for (int i = 0; i < self->driver->supported_color_modes.len; i++) {
                if (self->driver->supported_color_modes.modes[i] == color_mode) {
                    self->surface.color_mode = color_mode;
                    return CODE_SUCCESS;
                }
            }
            return error(CODE_UNSUPPORTED, "display does not support color mode: %i", color_mode);
        }
    }
}

display_addressing_mode_t display_get_addressing_mode(display_t *self) {
    if (self->addressing_mode == DISPLAY_ADDRESSING_MODE_DEFAULT) {
        return self->driver->default_addressing_mode;
    } else {
        return self->addressing_mode;
    }
}

size2_t display_get_resolution(display_t *self) {
    return drawing_surface_get_dimensions(&self->surface, true);
}

drawing_surface_rotation_t display_get_rotation(display_t *display) {
    return display->surface.rotation;
}

code_t display_set_rotation(display_t *display, drawing_surface_rotation_t rotation) {
    if (display->set_rotation != NULL) {
        // if this fails should we continue and rotate the drawing surface manually?
        // seems risky as it may leave the two out of sync...
        try_fail(display->set_rotation(display, rotation));
    }

    if (display->surface.rotation != rotation) {
        // display didn't rotate the drawing surface on its own, so we need to manually rotate it to match the requested rotation.
        try_fail(drawing_surface_rotate(&display->surface, rotation));
    }

    return CODE_SUCCESS;
}

size2_t display_get_native_resolution(display_t *self) {
    return (size2_t) {
        .width = self->driver->width,
        .height = self->driver->height
    };
}

bounds2_t display_get_bounds(display_t *self) {
    // TODO: should this pos be offset by the display win?
    // TODO: should the anchor be adjusted based on rotation or addressing mode?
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
    // TODO: it is not guaranteed that a display has a reset sequence or pins? so we shouldn't fail here 
    // if it is not implemented...
    code_t result = display_reset(self, false);

    if (result == CODE_UNIMPLEMENTED) {
        // allow for now unless all display drivers are able to implement a reset
        result = CODE_SUCCESS; // treat unimplemented reset as success for now
    } else if (IS_FAILURE(result)) {
        return error(result, "Failed to reset display");
    }

    if (init_args == NULL && self->driver->get_init_args != NULL) {
        byte_t _[DISPLAY_INIT_ARGS_LEN] = {0};
        try_fail(self->driver->get_init_args(self, _));
        init_args = _;
    }

    if (self->driver->init_seq != NULL) {
        // info("running init sequence for display: %s", debug_name_get(driver));
        try_fail(display_bus_run_seq(&self->bus, self->driver->init_seq, init_args));
    } else {
        warn("no init sequence for display: %s!", debug_name_get(self->driver));
        return CODE_PARTIAL_SUCCESS;
    }

    // the reset above put the controller's inversion back to its default
    if (self->inversion != DISPLAY_INVERSION_DEFAULT) {
        try_fail(display_set_inversion(self, self->inversion));
    }

    return CODE_SUCCESS;
}

void display_dispose(display_t *self) {
    // TODO: display_dispose
}

#endif