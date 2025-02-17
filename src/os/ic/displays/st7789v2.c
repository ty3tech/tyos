// // https://github.com/bablokb/pic-st7735
// // https://www.waveshare.com/wiki/0.96inch_LCD_Module

#include "t3/ic/displays/st7789v2.h"


#if OS_CAPS(IC_DISPLAYS_ST7789v2)


static byte_t __st7789v2_hw_reset_seq[] = {
    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(10),
    DBUS_PIN_LOW(DBUS_PINS_RST),
    DBUS_DLY(10),
    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(10),
};


static byte_t __st7789v2_init_seq[] = {
    DBUS_BEGIN_SEQ(),

    // DBUS_C(0x01), // software reset
    // DBUS_DLY(120),

    DBUS_PIN_HIGH(DBUS_PINS_RST), // hardware reset
    DBUS_DLY(10),
    DBUS_PIN_LOW(DBUS_PINS_RST),
    DBUS_DLY(10),
    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(10),

    DBUS_C(0x11), // Sleep exit
    DBUS_DLY(120),


    // DBUS_C(0x20), // display inversion off
    DBUS_C(0x21), // display inversion on

    DBUS_CAAA(0xB1, 0x05, 0x3A, 0x3A), // frame rate control - normal mode
    DBUS_CAAA(0xB2, 0x05, 0x3A, 0x3A), // frame rate control - idle mode / 8-colors
    DBUS_CVA(0xB3, 6, 0x05, 0x3A, 0x3A, 0x05, 0x3A, 0x3A), // frame rate control - partial mode + full colors

    DBUS_CA(0xB4, 0x03), // display inversion control

    DBUS_CAAA(0x0C0, 0x62, 0x02, 0x04), // power control 1
    // DBUS_CAAA(0x0C0, 0x1c, 0x1c, 0x04), // power control 1
    DBUS_CA(0xC1, 0xC0),        // power control 2
    DBUS_CAA(0xC2, 0x0D, 0x00), // power control 3 - op-amp current normal mode
    // DBUS_CAA(0xC2, 0x36, 0x00),         // power control 3 - op-amp current normal mode
    DBUS_CAA(0xC3, 0x8D, 0x6A), // power control 4 - op-amp current idle mode, full color
    // DBUS_CAA(0xC3, 0x89, 0x6A),         // power control 4 - op-amp current idle mode, 8 colors
    DBUS_CAA(0xC4, 0x8D, 0xEE), // power control 5 - op-amp current partial mode, full color
    // DBUS_CAA(0xC4, 0x9b, 0xEE),         // power control 5 - op-amp current partial mode, full color
    DBUS_CA(0xC5, 0x0E), // VCOM control 1
                         // Gamma (‘+’polarity) Correction Characteristics Setting
    DBUS_CVA(0xE0, 16,
        0x10, 0x0E, 0x02, 0x03,
        0x0E, 0x07, 0x02, 0x07,
        0x0A, 0x12, 0x27, 0x37,
        0x00, 0x0D, 0x0E, 0x10),
    //   // Gamma (‘-’polarity) Correction Characteristics Setting
    DBUS_CVA(0xE1, 16,
        0x10, 0x0E, 0x03, 0x03,
        0x0F, 0x06, 0x02, 0x08,
        0x0A, 0x13, 0x26, 0x36,
        0x00, 0x0D, 0x0E, 0x10),
    DBUS_CA(0x3A, 0x05), // // interface pixel format - rgb565
    DBUS_CIA(0x36, 0xA8),   // Memory Data Access Control (madctl)
    // DBUS_IA(0),
    // 7  6  5  4  3   2  1  0
    // MY MX MV ML RGB MH -- --
    // MY: row address order
    // MX: column address order
    // MV: row/column exchange
    // ML: vertical refresh order | 0=top to bottom | 1=bottom to top
    // RGB: color order | 0=RGB | 1=BGR
    // MH: horizontal refresh order | 0=left to right | 1=right to left
    // __st7735_write_byte(self, st7735_madctl_to_reg(self->base.madctl)),
    // __st7735_write_byte(self, 0xA8),

    // display on
    DBUS_C(0x29),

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

static uint8_t __st7789v2_madctl_to_reg(st7735_madctl_t madctl) {
    uint8_t reg = 0;
    reg |= madctl.my << 7;
    reg |= madctl.mx << 6;
    reg |= madctl.mv << 5;
    reg |= madctl.ml << 4;
    reg |= madctl.rgb << 3;
    reg |= madctl.mh << 2;
    return reg;
}

st7735_madctl_t __st7789v2_madctl_from_reg(uint8_t reg) {
    return (st7735_madctl_t){
        .my = (reg >> 7) & 0x1,
        .mx = (reg >> 6) & 0x1,
        .mv = (reg >> 5) & 0x1,
        .ml = (reg >> 4) & 0x1,
        .rgb = (reg >> 3) & 0x1,
        .mh = (reg >> 2) & 0x1,
    };
}


// /*******************************************************************************
// function:
// 	Setting backlight
// parameter	:
// 	  value : Range 0~1000   Duty cycle is value/1000	
// *******************************************************************************/
code_t st7789v2_set_backlight(st7735_t *self, float value) {
#if HAL_CAPS(PWM_OUT)
    // TODO: pwm controlled
	// DEV_Set_PWM(Value);
    if (self->backlight_pwm != NULL) {
        value = clampf(value, 0.0f, 1.0f);

        return pwmout_set_duty_cycle(self->backlight_pwm, UINT16_MAX * value);
    }

    return error(CODE_RESOURCE_UNAVAILABLE, "backlight_pwm was never set for st7735");
#else
    return CODE_HAL_CAPS_UNSUPPORTED;
#endif
}

static code_t __st7789v2_display_set_backlight(display_t *display, float value) {
    // return st7735_set_backlight(display->impl, value);
    return CODE_UNHANDLED;
}

static code_t __st7789v2_set_rotation(st7735_t *self, display_rotation_t r, bool send_cmd) {
    self->display->rotation = r % 4;

    switch (self->display->rotation) {
        case DISPLAY_ROTATION_0:
            self->madctl.mx = true;
            self->madctl.my = true;
            self->madctl.mv = false;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MY | ST7735_MADCTL_RGB;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->width, .y = self->display->height };
            // self->display->win.xstart = self->display->win.colstart;
            // self->display->win.ystart = self->display->win.rowstart;
            break;
        case DISPLAY_ROTATION_90:
            self->madctl.mx = false;
            self->madctl.my = true;
            self->madctl.mv = true;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->height, .y = self->display->width };
            // madctl = ST7735_MADCTL_MY | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            // self->display->win.ystart = self->display->win.colstart;
            // self->display->win.xstart = self->display->win.rowstart;
            break;
        case DISPLAY_ROTATION_180:
            self->madctl.mx = false;
            self->madctl.my = false;
            self->madctl.mv = false;
            // madctl = ST7735_MADCTL_RGB;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->width, .y = self->display->height };
            // self->display->win.xstart = self->display->win.colstart;
            // self->display->win.ystart = self->display->win.rowstart;
            break;
        case DISPLAY_ROTATION_270:
            self->madctl.mx = true;
            self->madctl.my = false;
            self->madctl.mv = true;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->height, .y = self->display->width };
            // self->display->win.ystart = self->display->win.colstart;
            // self->display->win.xstart = self->display->win.rowstart;
            break;
    }

    // self->display->win.xstart = (ST7735_DRIVER_WIDTH - rect_width(&self->display->surface.rect)) / 2;
    // self->display->win.ystart = (ST7735_DRIVER_HEIGHT - rect_height(&self->display->surface.rect)) / 2;

    if (self->madctl.mv) {
        // flip horizontal/vertical orientation
        self->display->win.xstart = (ST7789v2_DRIVER_HEIGHT - self->display->height) / 2;
        self->display->win.ystart = (ST7789v2_DRIVER_WIDTH - self->display->width) / 2;
    } else {
        self->display->win.xstart = (ST7789v2_DRIVER_WIDTH - self->display->width) / 2;
        self->display->win.ystart = (ST7789v2_DRIVER_HEIGHT - self->display->height) / 2;
    }

    if (send_cmd) {
        display_bus_run_seq(&self->display->bus, (byte_t[]) {
            DBUS_BEGIN_SEQ(),
            DBUS_CA(ST7735_MADCTL, __st7735_madctl_to_reg(self->madctl)),
            DBUS_END_SEQ()
        }, NULL);

        // __st7735_write_cmd(self, ST7735_MADCTL);
        // __st7735_write_byte(self, st7735_madctl_to_reg(self->madctl));
    }

    return CODE_SUCCESS;
}

// void st7735_set_rotation(st7735_t *self, display_rotation_t r) {
//     __st7735_set_rotation(self, r, true);
// }

static code_t __st7789v2_display_set_rotation(display_t *self, display_rotation_t r) {
    return __st7735_set_rotation((st7735_t*)self->impl, r, true);
}

static code_t __st7789v2_display_init_rotation(display_t *self, display_rotation_t r) {
    return __st7735_set_rotation((st7735_t*)self->impl, r, false);
}

static byte_t *__st7789v2_get_init_args(display_t *display) {
    st7735_t *self = display->impl;

    __st7789v2_set_rotation(self, display->rotation, false);

    byte_t *out_args = mem->alloc(sizeof(byte_t) * 1);
    out_args[0] = __st7789v2_madctl_to_reg(self->madctl);
    return out_args;
}

#if OS_CAPS(IO_SPI)
code_t st7789v2_spi_init(display_t *display, spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, 
    io_pin_t *blk, display_rotation_t rot, size2_t *resolution) {
    // TODO: make impl an arg so we don't alloc here?
    st7735_t *self = mem->alloc(sizeof(st7735_t));
    self->madctl = __st7789v2_madctl_from_reg(0b00000000);

    if (self == NULL) {
        return CODE_ALLOC_FAIL;
    }

    self->display = display;

    display_init_params_t params = {
        .display_impl = self,
        .resolution = resolution,
        .rotation = rot,
        .set_rotation = __st7789v2_display_init_rotation,
        .set_backlight = NULL,
        .init_args = (byte_t[1]){ __st7789v2_madctl_to_reg(self->madctl)},
        .get_init_args = __st7789v2_get_init_args,
        .bus_params = {
            .interface = DISPLAY_BUS_INTERFACE_SPI4,
            .impl = spi_slave,
        }
    };

#if HAL_CAPS(PWM_OUT)
    if (blk != NULL) {
        pwmout_result_t result;
        pwmout_t *pwm = pwmout_create(blk, 1000, 100000, false, &result);
        if (result == PWMOUT_OK) {
            self->backlight_pwm = pwm;

            st7789v2_set_backlight(self, 1.0);
            params.set_backlight = __st7789v2_display_set_backlight;
        } else {
            self->backlight_pwm = NULL;
            error(CODE_ERROR, "failed to create pwmout for backlight, pwmout_result: %i", result);
        }
    } else {
        self->backlight_pwm = NULL;
    }
#endif
    
    display_init_spi4(display, &display_driver_st7789v2, spi_slave, dc, rst, &params);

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

display_driver_t display_driver_st7789v2 = {
    debug_name_init("st7789v2_driver")
    .width = ST7789v2_DRIVER_WIDTH,
    .height = ST7789v2_DRIVER_HEIGHT,
    .supported_interfaces = {
        .interfaces = (display_bus_interface_t[]){
            DISPLAY_BUS_INTERFACE_PARALLEL6800,
            DISPLAY_BUS_INTERFACE_PARALLEL8080,
            DISPLAY_BUS_INTERFACE_SPI4,
            DISPLAY_BUS_INTERFACE_SPI3,
        },
        .len = 4,
    },
    .max_speed_hz = FREQ_MHZ(40),
    .supported_color_modes = {
        .len = 4,
        .modes = (color_mode_t[]){
            COLOR_MODE_RGB565,
            COLOR_MODE_GS111,
            COLOR_MODE_RGB444,
            COLOR_MODE_RGB666,
        }
    },
    .default_color_mode = COLOR_MODE_RGB565,
    .init_seq = __st7789v2_init_seq,
    .reset_seq = __st7789v2_hw_reset_seq,
    .set_addr_win_seq = __st7789v2_set_addr_win_seq,
    .addr_win_bitdepth = 16,
};

#endif