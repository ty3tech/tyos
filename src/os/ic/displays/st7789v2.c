// // https://github.com/bablokb/pic-st7735
// // https://www.waveshare.com/wiki/0.96inch_LCD_Module

#include "t3/ic/displays/st7789v2.h"


#if OS_CAPS(IC_DISPLAYS_ST7789v2)


static byte_t __st7789v2_hw_reset_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(100),
    DBUS_PIN_LOW(DBUS_PINS_RST),
    DBUS_DLY(100),
    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(150),

    DBUS_END_SEQ()
};


static byte_t __st7789v2_init_seq_esp[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_C(ST7789_SLPOUT),  // Sleep out
    DBUS_DLY(120),

    DBUS_C(ST7789_NORON),  // Normal display mode on

    // *** display and color format setting ***
    DBUS_CA(ST7789_MADCTL, ST7789_MADCTL_COLOR_ORDER),

    // JLX240 display datasheet
    DBUS_CAA(0xB6, 0x0A, 0x82), // Display Function Control

    DBUS_CA(ST7789_COLMOD, 0x85),
    DBUS_DLY(10),

    // *** ST7789V Frame rate setting ***
    DBUS_CAAAAA(ST7789_PORCTRL,
        0x0c,
        0x0c,
        0x00,
        0x33,
        0x33),

    DBUS_CA(ST7789_GCTRL, 0x35), // Voltages: VGH / VGL
    

    // *** ST7789V Power setting ***
    DBUS_CA(ST7789_VCOMS, 0x28),  // JLX240 display datasheet

    DBUS_CA(ST7789_LCMCTRL, 0x0C),

    DBUS_CAA(ST7789_VDVVRHEN, 0x01, 0xFF),

    DBUS_CA(ST7789_VRHS, 0x10),  // voltage VRHS 

    DBUS_CA(ST7789_VDVS, 0x20),

    DBUS_CA(ST7789_FRCTRL2, 0x0f),

    DBUS_CAA(ST7789_PWCTRL1, 0xa4, 0xa1),

    // *** ST7789V gamma setting ***
    DBUS_CVA(ST7789_PVGAMCTRL,
        14,
        0xd0,
        0x00,
        0x02,
        0x07,
        0x0a,
        0x28,
        0x32,
        0x44,
        0x42,
        0x06,
        0x0e,
        0x12,
        0x14,
        0x17),

    DBUS_CVA(ST7789_NVGAMCTRL,
        14,
        0xd0,
        0x00,
        0x02,
        0x07,
        0x0a,
        0x28,
        0x31,
        0x54,
        0x47,
        0x0e,
        0x1c,
        0x17,
        0x1b,
        0x1e),

    DBUS_C(ST7789_INVON),

    DBUS_DLY(120),  // NOLINT

    DBUS_C(ST7789_DISPON),  // Display on
    DBUS_DLY(120),           // NOLINT

    DBUS_END_SEQ()
};


static byte_t __st7789v2_init_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_CIA(0x36, 0), // MADCTL - memory data access control
    DBUS_CA(0x3A, 0x55), // COLMOD - interface pixel format
    DBUS_CAAAA(0x2A, 0x00, 0x00, 0x00, 0xF0), // CASET - column address set
    DBUS_CAAAA(0x2B, 0x00, 0x00, 0x00, 0xF0), // RASET - row address set

    // DBUS_CVA(0xB2, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33), // PORCTRL - porch control
    // DBUS_CA(0xB7, 0x35), // GCTRL - gate control
    // DBUS_CA(0xBB, 0x13), // VCOMS - VCOM setting
    // DBUS_CA(0xC0, 0x2C), // LCMCTRL - LCM control
    // DBUS_CA(0xC2, 0x01), // VDVVRHEN - VDV and VRH command enable
    // DBUS_CA(0xC3, 0x0B), // VRHS - VRH set 0x12
    // DBUS_CA(0xC4, 0x20), // VDVS - VDV set
    // DBUS_CA(0xC6, 0x0F), // FRCTRL2 - frame rate control in normal mode
    // DBUS_CAA(0xD0, 0xA4, 0xA1), // PWCTRL1 - power control 1

    // DBUS_CVA(0xE0, 14, 0x00, 0x03, 0x07, 0x08, 0x07, 0x15, 0x2A, 0x44, 0x42, 0x0A, 0x17, 0x18, 0x25, 0x27), // PVGAMCTRL - positive voltage gamma control
    // DBUS_CVA(0xE1, 14, 0x00, 0x03, 0x08, 0x07, 0x07, 0x23, 0x2A, 0x43, 0x42, 0x09, 0x18, 0x17, 0x25, 0x27), // NVGAMCTRL - negative voltage gamma control

    DBUS_C(0x21), // display inversion on
    DBUS_C(0x11), // Sleep exit
    DBUS_DLY(120),
    DBUS_C(0x29), // display on

    DBUS_END_SEQ()
};

static byte_t __st7789v2_set_addr_win_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_CIVA(0x2A, 0, 4), // set column address
    // DBUS_IVA(0, 4),
    // DBUS_OP_DATA_ARG, // xstart
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    // DBUS_OP_DATA_ARG, // xend
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    DBUS_CIVA(0x2B, 4, 4), // set page address
    // DBUS_IVA(4, 4),
    // DBUS_OP_DATA_ARG, // ystart
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    // DBUS_OP_DATA_ARG, // yend
    // DBUS_OP_DATA_ARG, // st7735 address is 16-bit
    DBUS_C(0x2C), // write to RAM

    DBUS_END_SEQ()
};

static uint8_t __st7789v2_madctl_to_reg(st7789v2_madctl_t madctl) {
    uint8_t reg = 0;
    reg |= madctl.my << 7;
    reg |= madctl.mx << 6;
    reg |= madctl.mv << 5;
    reg |= madctl.ml << 4;
    reg |= madctl.bgr << 3;
    reg |= madctl.mh << 2;
    return reg;
}

st7789v2_madctl_t __st7789v2_madctl_from_reg(uint8_t reg) {
    return (st7789v2_madctl_t){
        .my = (reg >> 7) & 0x1,
        .mx = (reg >> 6) & 0x1,
        .mv = (reg >> 5) & 0x1,
        .ml = (reg >> 4) & 0x1,
        .bgr = (reg >> 3) & 0x1,
        .mh = (reg >> 2) & 0x1,
    };
}

static code_t __st7789v2_update_madctl(st7789v2_t *self) {
    return display_bus_run_seq(&self->display->bus, (byte_t[]) {
        DBUS_BEGIN_SEQ(),
        DBUS_CA(ST7789v2_MADCTL, __st7789v2_madctl_to_reg(self->madctl)),
        DBUS_END_SEQ()
    }, NULL);
}


// /*******************************************************************************
// function:
// 	Setting backlight
// parameter	:
// 	  value : Range 0~1000   Duty cycle is value/1000	
// *******************************************************************************/
code_t st7789v2_set_backlight(st7789v2_t *self, float value) {
#if HAL_CAPS(PWM_OUT)
    // TODO: pwm controlled
	// DEV_Set_PWM(Value);
    if (self->backlight_pwm != NULL) {
        value = clampf(value, 0.0f, 1.0f);

        return pwmout_set_duty_cycle(self->backlight_pwm,  value);
    }

    return error(CODE_RESOURCE_UNAVAILABLE, "backlight_pwm was never set for st7789v2_t");
#else
    return CODE_HAL_CAPS_UNSUPPORTED;
#endif
}

static code_t __st7789v2_display_set_backlight(display_t *display, float value) {
    st7789v2_t *self = display->impl;
    return st7789v2_set_backlight(self, value);
}

static code_t __st7789v2_set_rotation(st7789v2_t *self, drawing_surface_rotation_t r, bool send_cmd) {
    if (self->display->surface.rotation != r) {
        try_fail(drawing_surface_rotate(&self->display->surface, r));
    }

    switch (self->display->surface.rotation) {
        case DRAWING_SURFACE_ROTATION_0:
            self->madctl.mx = true;
            self->madctl.my = true;
            self->madctl.mv = false;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MY | ST7735_MADCTL_RGB;
            // self->display->surface.rect.br = (pt2_t){ .x = self->display->width, .y = self->display->height };
            // self->display->win.xstart = self->display->win.colstart;
            // self->display->win.ystart = self->display->win.rowstart;
            break;
        case DRAWING_SURFACE_ROTATION_90:
            self->madctl.mx = false;
            self->madctl.my = true;
            self->madctl.mv = true;
            // self->display->surface.rect.br = (pt2_t){ .x = self->display->height, .y = self->display->width };
            // madctl = ST7735_MADCTL_MY | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            // self->display->win.ystart = self->display->win.colstart;
            // self->display->win.xstart = self->display->win.rowstart;
            break;
        case DRAWING_SURFACE_ROTATION_180:
            self->madctl.mx = false;
            self->madctl.my = false;
            self->madctl.mv = false;
            // madctl = ST7735_MADCTL_RGB;
            // self->display->surface.rect.br = (pt2_t){ .x = self->display->width, .y = self->display->height };
            // self->display->win.xstart = self->display->win.colstart;
            // self->display->win.ystart = self->display->win.rowstart;
            break;
        case DRAWING_SURFACE_ROTATION_270:
            self->madctl.mx = true;
            self->madctl.my = false;
            self->madctl.mv = true;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            // self->display->surface.rect.br = (pt2_t){ .x = self->display->height, .y = self->display->width };
            // self->display->win.ystart = self->display->win.colstart;
            // self->display->win.xstart = self->display->win.rowstart;
            break;
    }

    // self->display->win.xstart = (ST7735_DRIVER_WIDTH - rect2_width(&self->display->surface.rect)) / 2;
    // self->display->win.ystart = (ST7735_DRIVER_HEIGHT - rect2_height(&self->display->surface.rect)) / 2;

    // TODO: display implementation should not be reaching through the display to change these...
    // instead the display will calculate these based on rotation when it needs them
    // if (self->madctl.mv) {
    //     // flip horizontal/vertical orientation
    //     self->display->win.xstart = (ST7789v2_DRIVER_HEIGHT - self->display->height) / 2;
    //     self->display->win.ystart = (ST7789v2_DRIVER_WIDTH - self->display->width) / 2;
    // } else {
    //     self->display->win.xstart = (ST7789v2_DRIVER_WIDTH - self->display->width) / 2;
    //     self->display->win.ystart = (ST7789v2_DRIVER_HEIGHT - self->display->height) / 2;
    // }

    if (send_cmd) {
        return __st7789v2_update_madctl(self);
    }

    return CODE_SUCCESS;
}

static code_t __st7789v2_set_color_mode(display_t *display, color_mode_t color_mode) {
    validate(display != NULL);

    if (display->surface.color_mode == color_mode) {
        return CODE_SUCCESS;
    }
    
    validate(display->surface.color_mode != COLOR_MODE_DEFAULT);
    validate(display->impl != NULL);
    
    st7789v2_t *self = display->impl;
    
    display->surface.color_mode = color_mode;
    if (display->surface.color_mode >= COLOR_MODE_BGR444 && display->surface.color_mode <= COLOR_MODE_ABGR8888) {
        self->madctl.bgr = true;
    } else {
        // should already be false, but just in case
        self->madctl.bgr = false;
    }
    __st7789v2_update_madctl(self);
}

static code_t __st7789v2_display_set_rotation(display_t *self, drawing_surface_rotation_t r) {
    return __st7789v2_set_rotation((st7789v2_t*)self->impl, r, true);
}

static code_t __st7789v2_display_init_rotation(display_t *self, drawing_surface_rotation_t r) {
    return __st7789v2_set_rotation((st7789v2_t*)self->impl, r, false);
}

static byte_t *__st7789v2_get_init_args(display_t *display, byte_t init_args_data[DISPLAY_INIT_ARGS_LEN]) {
    st7789v2_t *self = display->impl;
    __st7789v2_set_rotation(self, display->surface.rotation, false);
    init_args_data[0] = __st7789v2_madctl_to_reg(self->madctl);
    return init_args_data;
}

st7789v2_t *st7789v2_create(display_t *display, io_pin_t *dc, io_pin_t *rst, 
    io_pin_t *blk, display_config_t *config) {
    st7789v2_t *self = mem->alloc(sizeof(st7789v2_t));

    if (self == NULL) {
        error(CODE_ALLOC_FAIL, "st7789v2_create: failed to alloc st7789v2_t");
        return NULL;
    }

    if_not_try(st7789v2_init(self, display, dc, rst, blk, config)) {
        mem->free(self);
        return NULL;
    }

    return self;
}

static code_t __st7789v2_init(st7789v2_t *self, display_t *display, io_pin_t *dc, io_pin_t *rst, 
    io_pin_t *blk, display_config_t *config, bool init_display) {
    if (config == NULL) {
        config = &DISPLAY_CONFIG();
    }
        
    self->display = display;
    self->madctl = __st7789v2_madctl_from_reg(0b00000000);

    config->display_impl = self;
    config->set_rotation = __st7789v2_display_init_rotation;
    config->set_color_mode = __st7789v2_set_color_mode;
    config->init_args = (byte_t[1]){ __st7789v2_madctl_to_reg(self->madctl)};
    config->get_init_args = __st7789v2_get_init_args;

#if HAL_CAPS(PWM_OUT)
    if (blk != NULL) {
        pwmout_result_t result;
        // pwmout_t *pwm = pwmout_create(blk, 1000, 100000, false, &result);
        pwmout_t *pwm = NULL;
        if_try(board_claim_available_pwmout(&BOARD_LOCAL, &pwm)) {
            pwmout_config_t pwm_cfg = PWMOUT_CONFIG(
                .duty = 1.0f,
                .frequency = 100000,
                .pin = blk,
                .variable_frequency = false,
                .is_enabled = true,
            );

            if_try(pwmout_configure(pwm, &pwm_cfg, &result) && result == PWMOUT_OK) {
                self->backlight_pwm = pwm;

                st7789v2_set_backlight(self, 1.0);
                config->set_backlight = __st7789v2_display_set_backlight;
            } else {
                self->backlight_pwm = NULL;
                error(CODE_ERROR, "failed to create pwmout for backlight, pwmout_result: %i", result);
            }
        } else {
            self->backlight_pwm = NULL;
            error(CODE_ERROR, "failed to claim pwmout for backlight, board_claim_available_pwmout failed");
        }
    } else {
        self->backlight_pwm = NULL;
    }
#endif

    display->set_rotation = __st7789v2_display_set_rotation;

    if (init_display) {
        // if not, we are being called from st7789v2_spi_init or another interface entry point that will call display_init
        try_fail(display_init(display, &display_driver_st7789v2, config));
    }
    
    return CODE_SUCCESS;
}

code_t st7789v2_init(st7789v2_t *self, display_t *display, io_pin_t *dc, io_pin_t *rst, 
    io_pin_t *blk, display_config_t *config) {
    return __st7789v2_init(self, display, dc, rst, blk, config, true);
}

#if OS_CAPS(IO_SPI)
st7789v2_t *st7789v2_spi_create(display_t *display, spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, 
    io_pin_t *blk, display_config_t *config) {
    // TODO: make impl an arg so we don't alloc here?
    st7789v2_t *self = MALLOC0(sizeof(st7789v2_t));
    if (self == NULL) {
        error(CODE_ALLOC_FAIL, "st7789v2_spi_create: failed to alloc st7789v2_spi_create_t");
        return NULL;
    }

    if_not_try(st7789v2_init(self, display, dc, rst, blk, config)) {
        FREE(self);
        return NULL;
    }

    return self;
}

code_t st7789v2_spi_init(st7789v2_t *self, display_t *display, spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, 
    io_pin_t *blk, display_config_t *config) {
    validate_not_null(spi_slave);

    if (config == NULL) {
        config = &DISPLAY_CONFIG();
    }

    spi_slave->config.baudrate = display_driver_st7789v2.max_speed_hz;
    config->bus_params.interface = DISPLAY_BUS_INTERFACE_SPI4;
    config->bus_params.impl = spi_slave;
    config->bus_params.pins[DBUS_PINS_SPI_CS] = spi_slave->cs;
    config->bus_params.pins[DBUS_PINS_RST] = rst;
    config->bus_params.pins[DBUS_PINS_SPI4_DC] = dc;

    __st7789v2_init(self, display, dc, rst, blk, config, false);

    // TODO: most of the below code is duplicated from st7789v2_init, merge these two
    // this means we need to pass in a display_config_t to st7789v2_spi_init
    // self->madctl = __st7789v2_madctl_from_reg(0b00000000);
    // self->display = display;
    // display->impl = self;



    // display_config_t params = {
    //     .display_impl = self,
    //     .resolution = resolution,
    //     .rotation = rot,
    //     .set_rotation = __st7789v2_display_init_rotation,
    //     .set_backlight = NULL,
    //     .set_color_mode = __st7789v2_set_color_mode,
    //     .init_args = (byte_t[1]){ __st7789v2_madctl_to_reg(self->madctl)},
    //     .get_init_args = __st7789v2_get_init_args,
    //     .bus_params = {
    //         .interface = DISPLAY_BUS_INTERFACE_SPI4,
    //         .impl = spi_slave,
    //         .custom_interface = custom_interface
    //     }
    // };

// #if HAL_CAPS(PWM_OUT)
//     if (blk != NULL) {
//         pwmout_result_t result;
//         pwmout_t *pwm = pwmout_create(blk, 1000, 100000, false, &result);
//         if (result == PWMOUT_OK) {
//             self->backlight_pwm = pwm;

//             st7789v2_set_backlight(self, 1.0);
//             params.set_backlight = __st7789v2_display_set_backlight;
//         } else {
//             self->backlight_pwm = NULL;
//             error(CODE_ERROR, "failed to create pwmout for backlight, pwmout_result: %i", result);
//         }
//     } else {
//         self->backlight_pwm = NULL;
//     }
// #endif
    
    display_init_spi4(display, &display_driver_st7789v2, spi_slave, dc, rst, config);

    display->set_rotation = __st7789v2_display_set_rotation;


    return CODE_SUCCESS;
}

void st7789v2_dispose(st7789v2_t *self) {
#if HAL_CAPS(PWM_OUT)
    if (self->backlight_pwm != NULL) {
        pwmout_dispose(self->backlight_pwm);
        mem->free(self->backlight_pwm);
        self->backlight_pwm = NULL;
    }
#endif
}
#endif

display_driver_t display_driver_st7789v2 = (display_driver_t){
    debug_name_init("st7789v2_driver")
    .width = ST7789v2_DRIVER_WIDTH,
    .height = ST7789v2_DRIVER_HEIGHT,
    .supported_interfaces = {
        .interfaces = (display_bus_interface_t[]){
            DISPLAY_BUS_INTERFACE_PARALLEL8080,
            DISPLAY_BUS_INTERFACE_PARALLEL8080_II,
            DISPLAY_BUS_INTERFACE_SPI4,
            DISPLAY_BUS_INTERFACE_SPI3,
        },
        .len = 4,
    },
    .max_speed_hz = FREQ_MHZ(40),
    .serial_config = SERIAL_CONFIG(
        .baudrate = FREQ_MHZ(40),
    ),
    .supported_color_modes = {
        .len = 4,
        .modes = (color_mode_t[]){
            COLOR_MODE_RGB565,
            COLOR_MODE_RGB111,
            COLOR_MODE_RGB444,
            COLOR_MODE_RGB666,
        }
    },
    .mode_change = {
        .mode_change_type = DBUS_MODE_CHANGE_TYPE_PIN,
        .pins_cad = DBUS_CAD_011,
    },
    .default_addressing_mode = DISPLAY_ADDRESSING_MODE_HORIZONTAL,
    .default_color_mode = COLOR_MODE_RGB565,
    .init_seq = __st7789v2_init_seq,
    .reset_seq = __st7789v2_hw_reset_seq,
    .set_addr_win_seq = __st7789v2_set_addr_win_seq,
    .addr_win_bitdepth = 16,
    .cs_mode = IO_PIN_ACTIVE_LOW,
    .rst_mode = IO_PIN_ACTIVE_LOW,
    .use_seq_for_pin_ops = false,
};

#endif









