// // https://github.com/bablokb/pic-st7735
// // https://www.waveshare.com/wiki/0.96inch_LCD_Module

#include "t3/ic/displays/st7735.h"


#if OS_CAPS(IC_DISPLAYS_ST7735)


// #include <stdint.h>
// #include <stdlib.h>
// #include "t3/ic/displays/frame_buf.h"
// #include "t3/core/time.h"
// #include "t3/io/pins.h"
// #include "t3/io/board.h"

// #if defined(TFT_ENABLE_TEXT) && ! defined(TFT_ENABLE_FONTS)
// #include "t3/gui/fonts.h"
// #endif


// static code_t __st7735_display_set_backlight(display_t *display, float value);
// static code_t __st7735_display_set_rotation(display_t *display, drawing_surface_rotation_t r);
// static void __st7735_set_rotation(st7735_t *self, drawing_surface_rotation_t r, bool send_cmd);


// static code_t __st7735_write_cmd(st7735_t *self, byte_t cmd) {
//     return display_bus_write_cmd(&self->base.bus, &cmd, 1);
// }

// static code_t __st7735_write_byte(st7735_t *self, byte_t data) {
//     return display_bus_write_data(&self->base.bus, &data, 1);
// }

// static void __st7735_init_hw(st7735_t *self) {
//     // display_bus_reset(&self->base.bus);

// 	//************* Start Initial Sequence **********// 
// 	__st7735_write_cmd(self, 0x11);//Sleep exit 
// 	sleep_ms(120);
// 	__st7735_write_cmd(self, 0x21); 
// 	__st7735_write_cmd(self, 0x21); 

//     // frame rate control
// 	__st7735_write_cmd(self, 0xB1); 
// 	__st7735_write_byte(self, 0x05);
// 	__st7735_write_byte(self, 0x3A);
// 	__st7735_write_byte(self, 0x3A);

//     // frame rate control
// 	__st7735_write_cmd(self, 0xB2);
// 	__st7735_write_byte(self, 0x05);
// 	__st7735_write_byte(self, 0x3A);
// 	__st7735_write_byte(self, 0x3A);

//     // frame rate control
// 	__st7735_write_cmd(self, 0xB3); 
// 	__st7735_write_byte(self, 0x05);  
// 	__st7735_write_byte(self, 0x3A);
// 	__st7735_write_byte(self, 0x3A);
// 	__st7735_write_byte(self, 0x05);
// 	__st7735_write_byte(self, 0x3A);
// 	__st7735_write_byte(self, 0x3A);

//     // display inversion control
// 	__st7735_write_cmd(self, 0xB4);
// 	__st7735_write_byte(self, 0x03);

//     // power control 1
// 	__st7735_write_cmd(self, 0xC0);
// 	__st7735_write_byte(self, 0x62);
// 	__st7735_write_byte(self, 0x02);
// 	__st7735_write_byte(self, 0x04);

//     // power control 2
// 	__st7735_write_cmd(self, 0xC1);
// 	__st7735_write_byte(self, 0xC0);

//     // power control 3
// 	__st7735_write_cmd(self, 0xC2);
// 	__st7735_write_byte(self, 0x0D);
// 	__st7735_write_byte(self, 0x00);

//     // power control 4
// 	__st7735_write_cmd(self, 0xC3);
// 	__st7735_write_byte(self, 0x8D);
// 	__st7735_write_byte(self, 0x6A);   

//     // power control 5
// 	__st7735_write_cmd(self, 0xC4);
// 	__st7735_write_byte(self, 0x8D); 
// 	__st7735_write_byte(self, 0xEE); 

//     // VCOM control 1
// 	__st7735_write_cmd(self, 0xC5);  /*VCOM*/
// 	__st7735_write_byte(self, 0x0E); // -0.775

//     // Gamma (‘+’polarity) Correction Characteristics Setting
// 	__st7735_write_cmd(self, 0xE0);
// 	__st7735_write_byte(self, 0x10);
// 	__st7735_write_byte(self, 0x0E);
// 	__st7735_write_byte(self, 0x02);
// 	__st7735_write_byte(self, 0x03);
// 	__st7735_write_byte(self, 0x0E);
// 	__st7735_write_byte(self, 0x07);
// 	__st7735_write_byte(self, 0x02);
// 	__st7735_write_byte(self, 0x07);
// 	__st7735_write_byte(self, 0x0A);
// 	__st7735_write_byte(self, 0x12);
// 	__st7735_write_byte(self, 0x27);
// 	__st7735_write_byte(self, 0x37);
// 	__st7735_write_byte(self, 0x00);
// 	__st7735_write_byte(self, 0x0D);
// 	__st7735_write_byte(self, 0x0E);
// 	__st7735_write_byte(self, 0x10);

//     // Gamma (‘-’polarity) Correction Characteristics Setting
// 	__st7735_write_cmd(self, 0xE1);
// 	__st7735_write_byte(self, 0x10);
// 	__st7735_write_byte(self, 0x0E);
// 	__st7735_write_byte(self, 0x03);
// 	__st7735_write_byte(self, 0x03);
// 	__st7735_write_byte(self, 0x0F);
// 	__st7735_write_byte(self, 0x06);
// 	__st7735_write_byte(self, 0x02);
// 	__st7735_write_byte(self, 0x08);
// 	__st7735_write_byte(self, 0x0A);
// 	__st7735_write_byte(self, 0x13);
// 	__st7735_write_byte(self, 0x26);
// 	__st7735_write_byte(self, 0x36);
// 	__st7735_write_byte(self, 0x00);
// 	__st7735_write_byte(self, 0x0D);
// 	__st7735_write_byte(self, 0x0E);
// 	__st7735_write_byte(self, 0x10);

//     // interface pixel format
// 	__st7735_write_cmd(self, 0x3A); 
// 	__st7735_write_byte(self, 0x05); // RGB565

//     // Memory Data Access Control
// 	__st7735_write_cmd(self, 0x36);
//     // 7  6  5  4  3   2  1  0
//     // MY MX MV ML RGB MH -- --
//     // MY: row address order
//     // MX: column address order
//     // MV: row/column exchange
//     // ML: vertical refresh order | 0=top to bottom | 1=bottom to top
//     // RGB: color order | 0=RGB | 1=BGR
//     // MH: horizontal refresh order | 0=left to right | 1=right to left
//     __st7735_write_byte(self, st7735_madctl_to_reg(self->base.madctl));
// 	// __st7735_write_byte(self, 0xA8);

//     // display function control
//     // __st7735_write_cmd(self, 0xB1);
// 	// __st7735_write_byte(self, 0xA8);

//     // display on
// 	__st7735_write_cmd(self, 0x29);
// }

// /*
//   SPI displays set an address window rectangle for blitting pixels
//   Parameter1:  x0 Top left corner x coordinate
//   Parameter2:  y0 Top left corner y coordinate
//   Parameter3:  x1 Lower right corner x coordinate
//   Parameter4:  y1 Lower right corner y coordinate
//  https://en.wikipedia.org/wiki/Bit_blit
// */
// static code_t __st7735_display_set_addr_win(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h) {
// // void __st7735_set_addr_win(st7735_t *self, uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
//     // this driver natively supports resolutions up to 132x162
//     // not all displays are this size, so offset indicates the difference
//     // between the display size and driver size so that the screen
//     // is always centered.

//     // also, for some reason these commands take 16bit values even though the 
//     // driver doesn't support dimensions over 8bit... so we could shift the
//     // first byte >> 8 for good measure but, is should effectively always be 0.

//     // st7735_t *self = display->impl;

//     __st7735_write_cmd(self, ST7735_CASET);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, x0 + self->base.win.xstart);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, (x0 + (w - 1)) + self->base.win.xstart);
//     __st7735_write_cmd(self, ST7735_RASET);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, y0 + self->base.win.ystart);
//     __st7735_write_byte(self, 0);
//     __st7735_write_byte(self, (y0 + (h - 1)) + self->base.win.ystart);
//     __st7735_write_cmd(self, ST7735_RAMWR); // Write to RAM

//     return CODE_SUCCESS;
// }

// // static code_t __st7735_create_frame_buf(frame_buf_t *frame_buf, display_t *display, rect2_t rect) {
// //     st7735_t *self = display->impl;
// //     return frame_buf_init(frame_buf, display->width, display->height, display->surface.color_mode, display->rotation);
// // }

// code_t st7735_init(st7735_t *self, display_dim_t width,
//     display_dim_t height, drawing_surface_rotation_t r, spi_bus_t *spi, io_pin_t *dc, 
//     io_pin_t *rst, io_pin_t *blk) {
//     validate(spi != NULL);
//     validate(dc != NULL);


//     spi->config.baudrate = 1000000; // 1Mhz
//     spi->config.phase = SERIAL_PHASE_0;
//     spi->config.polarity = SERIAL_POLARITY_0;
//     spi_bus_configure(spi);
    
//     // io_pin_set_function(self->cs->pin_num, IO_PIN_FUNC_GPIO);
//     // io_pin_set_pull(self->cs, IO_PULL_UP);
//     // cs->value.set(self->cs, 1);
//     // io_pin_set_function(self->dc->pin_num, IO_PIN_FUNC_GPIO);
//     // dc->value.set(self->dc, 0);
//     // if (rst != NULL) {
//     //     io_pin_set_function(self->rst->pin_num, IO_PIN_FUNC_GPIO);
//     //     io_pin_set_pull(self->rst, IO_PULL_UP);
//     //     self->rst->value.set(self->rst, 0);
//     // }

//     if (blk != NULL) {
//         pwmout_result_t result;
//         pwmout_t *pwm = pwmout_create(blk, 1000, 100000, false, &result);
//         if (result == PWMOUT_OK) {
//             self->backlight_pwm = pwm;

//             st7735_set_backlight(self, 1.0);
//         } else {
//             self->backlight_pwm = NULL;
//             error(CODE_ERROR, "failed to create pwmout for backlight, pwmout_result: %i", result);
//         }
//     } else {
//         self->backlight_pwm = NULL;
//     }

//     color_modes_t supported_color_modes = {
//         .modes = (color_mode_t[]){
//             COLOR_MODE_GS111,
//             COLOR_MODE_RGB444,
//             COLOR_MODE_RGB565,
//             COLOR_MODE_RGB666,
//         },
//         .len = 4
//     };

//     // display_init(&self->base, self, width, height, supported_color_modes, COLOR_MODE_RGB565, 
//     //     DISPLAY_BUS_INTERFACE_SPI4, MHZ(40),
//     //     spi, dc, rst,
//     //     __st7735_display_set_addr_win,
//     //     NULL);

//     self->base.madctl.rgb = true; // RGB format
//     self->base.madctl.ml = false; // vsync top to bottom
//     self->base.madctl.mh = false; // hsync left to right

//     // set interface functions
//     // self->base.write_cmd = __st7735_display_write_cmd;
//     // self->base.write_data = __st7735_display_write_data;
//     self->base.set_addr_win = __st7735_display_set_addr_win;
//     self->base.can_set_backlight = display_caps_true;
//     self->base.can_rotate = display_caps_true;
//     self->base.can_scroll = display_caps_true;
//     self->base.set_backlight = __st7735_display_set_backlight;
//     self->base.set_rotation = __st7735_display_set_rotation;

//     __st7735_set_rotation(self, r, false);
//     __st7735_init_hw(self);

//     return CODE_SUCCESS;
// }

static byte_t __st7735_hw_reset_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(10),
    DBUS_PIN_LOW(DBUS_PINS_RST),
    DBUS_DLY(10),
    DBUS_PIN_HIGH(DBUS_PINS_RST),
    DBUS_DLY(10),

    DBUS_END_SEQ()
};

static uint8_t __st7735_madctl_to_reg(st7735_madctl_t madctl) {
    uint8_t reg = 0;
    reg |= madctl.my << 7;
    reg |= madctl.mx << 6;
    reg |= madctl.mv << 5;
    reg |= madctl.ml << 4;
    reg |= madctl.rgb << 3;
    reg |= madctl.mh << 2;
    return reg;
}

st7735_madctl_t __st7735_madctl_from_reg(uint8_t reg) {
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
code_t st7735_set_backlight(st7735_t *self, float value) {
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

static code_t __st7735_display_set_backlight(display_t *display, float value) {
    // return st7735_set_backlight(display->impl, value);
    return CODE_UNHANDLED;
}

// void __st7735_invert_display(st7735_t *self, bool invert) {
//     if (invert) {
//         __st7735_write_cmd(self, ST7735_INVON);
//     } else {
//         __st7735_write_cmd(self, ST7735_INVOFF);
//     }
// }

// // TODO: display scrolling
// #ifdef TFT_ENABLE_SCROLL
// // void __st7735_set_scroll_def(st7735_t *self, uint8_t top_fix_height, uint8_t bottom_fix_height, bool _scroll_direction) {
// //     uint8_t scroll_height;
// //     scroll_height = self->base.height - top_fix_height - bottom_fix_height;
// //     __st7735_write_cmd(self, ST7735_VSCRDEF);
// //     __st7735_write_byte(self, 0x00);
// //     __st7735_write_byte(self, top_fix_height);
// //     __st7735_write_byte(self, 0x00);
// //     __st7735_write_byte(self, scroll_height);
// //     __st7735_write_byte(self, 0x00);
// //     __st7735_write_byte(self, bottom_fix_height);
// //     __st7735_write_cmd(self, ST7735_MADCTL);
// //     if (_scroll_direction) {
// //         if(self->pcb_type == 0){
// //             __st7735_write_byte(self, 0xD8);
// //         }
// //         if(self->pcb_type == 1){
// //             __st7735_write_byte(self, 0xD0);
// //         }
// //         if(self->pcb_type == 2){
// //             __st7735_write_byte(self, 0x18);
// //         }
// //     } else {
// //         if (self->pcb_type == 0){
// //             __st7735_write_byte(self, 0xC8);
// //         }
// //         if (self->pcb_type == 1){
// //             __st7735_write_byte(self, 0xC0);
// //         }
// //         if (self->pcb_type == 2){
// //             __st7735_write_byte(self, 0x08);
// //         }
// //     }
// // }

// // void __st7735_vertical_scroll(st7735_t *self, uint8_t _vsp) {
// //     __st7735_write_cmd(self, ST7735_VSCRSADD);
// //     __st7735_write_byte(self, 0x00);
// //     __st7735_write_byte(self, _vsp);
// // }

// // void __st7355_normal_display(st7735_t *self) {
// //     __st7735_write_cmd(self, ST7735_NORON);
// // }

// #endif

static code_t __st7735_set_rotation(st7735_t *self, drawing_surface_rotation_t r, bool send_cmd) {
    self->display->surface.rotation = r % 4;

    switch (self->display->surface.rotation) {
        case DRAWING_SURFACE_ROTATION_0:
            self->madctl.mx = true;
            self->madctl.my = true;
            self->madctl.mv = false;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MY | ST7735_MADCTL_RGB;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->width, .y = self->display->height };
            // self->display->win.xstart = self->display->win.colstart;
            // self->display->win.ystart = self->display->win.rowstart;
            break;
        case DRAWING_SURFACE_ROTATION_90:
            self->madctl.mx = false;
            self->madctl.my = true;
            self->madctl.mv = true;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->height, .y = self->display->width };
            // madctl = ST7735_MADCTL_MY | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            // self->display->win.ystart = self->display->win.colstart;
            // self->display->win.xstart = self->display->win.rowstart;
            break;
        case DRAWING_SURFACE_ROTATION_180:
            self->madctl.mx = false;
            self->madctl.my = false;
            self->madctl.mv = false;
            // madctl = ST7735_MADCTL_RGB;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->width, .y = self->display->height };
            // self->display->win.xstart = self->display->win.colstart;
            // self->display->win.ystart = self->display->win.rowstart;
            break;
        case DRAWING_SURFACE_ROTATION_270:
            self->madctl.mx = true;
            self->madctl.my = false;
            self->madctl.mv = true;
            // madctl = ST7735_MADCTL_MX | ST7735_MADCTL_MV | ST7735_MADCTL_RGB;
            self->display->surface.rect.br = (pt2_t){ .x = self->display->height, .y = self->display->width };
            // self->display->win.ystart = self->display->win.colstart;
            // self->display->win.xstart = self->display->win.rowstart;
            break;
    }

    // self->display->win.xstart = (ST7735_DRIVER_WIDTH - rect2_width(&self->display->surface.rect)) / 2;
    // self->display->win.ystart = (ST7735_DRIVER_HEIGHT - rect2_height(&self->display->surface.rect)) / 2;

    if (self->madctl.mv) {
        // flip horizontal/vertical orientation
        self->display->win.xstart = (ST7735_DRIVER_HEIGHT - self->display->height) / 2;
        self->display->win.ystart = (ST7735_DRIVER_WIDTH - self->display->width) / 2;
    } else {
        self->display->win.xstart = (ST7735_DRIVER_WIDTH - self->display->width) / 2;
        self->display->win.ystart = (ST7735_DRIVER_HEIGHT - self->display->height) / 2;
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

// void st7735_set_rotation(st7735_t *self, drawing_surface_rotation_t r) {
//     __st7735_set_rotation(self, r, true);
// }

static code_t __st7735_display_set_rotation(display_t *self, drawing_surface_rotation_t r) {
    return __st7735_set_rotation((st7735_t*)self->impl, r, true);
}

static code_t __st7735_display_init_rotation(display_t *self, drawing_surface_rotation_t r) {
    return __st7735_set_rotation((st7735_t*)self->impl, r, false);
}

static byte_t *__st7735_get_init_args(display_t *display, byte_t init_args_data[DISPLAY_INIT_ARGS_LEN]) {
    st7735_t *self = display->impl;
    __st7735_set_rotation(self, display->surface.rotation, false);
    init_args_data[0] = __st7735_madctl_to_reg(self->madctl);
    return init_args_data;
}

#if OS_CAPS(IO_SPI)
code_t st7735_spi_init(display_t *display, spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, 
    io_pin_t *blk, drawing_surface_rotation_t rot, size2_t *resolution) {
    // TODO: make impl an arg so we don't alloc here?
    st7735_t *self = mem->alloc(sizeof(st7735_t));
    self->madctl = __st7735_madctl_from_reg(0b00000000);
    self->backlight_pwm = NULL;

    if (self == NULL) {
        return CODE_ALLOC_FAIL;
    }

    self->display = display;

    display_config_t params = {
        .display_impl = self,
        .resolution = resolution,
        .rotation = rot,
        .set_rotation = __st7735_display_init_rotation,
        .set_backlight = NULL,
        .init_args = (byte_t[1]){ __st7735_madctl_to_reg(self->madctl)},
        .get_init_args = __st7735_get_init_args,
        .bus_params = {
            .interface = DISPLAY_BUS_INTERFACE_SPI4,
            .impl = spi_slave,
        }
    };

#if HAL_CAPS(PWM_OUT)
    if (blk != NULL) {
        pwmout_t *pwm;
        if_try(board_claim_available_pwmout(&BOARD_LOCAL, &pwm)) {
            pwmout_result_t result;
            pwmout_config_t pwm_cfg = PWMOUT_CONFIG();
            pwm_cfg.duty = 0.5f; //1000;
            pwm_cfg.frequency = 100000;
            pwm_cfg.variable_frequency = false;
            if_try(pwmout_configure(pwm, &pwm_cfg, &result)) {
                if (result == PWMOUT_OK) {
                    self->backlight_pwm = pwm;

                    st7735_set_backlight(self, 1.0);
                    params.set_backlight = __st7735_display_set_backlight;
                } else {
                    error(CODE_ERROR, "failed to create pwmout for backlight, pwmout_result: %i", result);
                }
            } else {
                error(_os_code, "st7735_spi_init: failed to configure PWM for backlight");
            }

            if (self->backlight_pwm == NULL && pwm != NULL) {
                try(hw_claims_release(&BOARD_LOCAL.pwm.claims, pwm->inst_num));
            }
        }
    } else {
        self->backlight_pwm = NULL;
    }
#endif
    
    display_init_spi4(display, &display_driver_st7735, spi_slave, dc, rst, &params);

    display->set_rotation = __st7735_display_set_rotation;

    return CODE_SUCCESS;
}

void st7735_dispose(st7735_t *self) {
#if HAL_CAPS(PWM_OUT)
    if (self->backlight_pwm != NULL) {
        pwmout_dispose(self->backlight_pwm);
        mem->free(self->backlight_pwm);
        self->backlight_pwm = NULL;
    }
#endif
}
#endif

display_driver_t display_driver_st7735 = {
    debug_name_init("st7735_driver")
    .width = ST7735_DRIVER_WIDTH,
    .height = ST7735_DRIVER_HEIGHT,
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
    .serial_config = SERIAL_CONFIG(
        .baudrate = FREQ_MHZ(40),
        .bitorder = BIT_ORDER_MSB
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
    .default_color_mode = COLOR_MODE_RGB565,
    .init_seq = __st7735_init_seq,
    .reset_seq = __st7735_hw_reset_seq,
    .set_addr_win_seq = __st7735_set_addr_win_seq,
    .addr_win_bitdepth = 16,
};

#endif