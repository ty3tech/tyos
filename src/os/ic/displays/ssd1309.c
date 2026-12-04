#include "t3/ic/displays/ssd1309.h"


#if OS_CAPS(IC_DISPLAYS_SSD1309)


// static void __ssd1309_write_cmd(ssd1309_t *self, uint8_t cmd) {
//     display_bus_write_cmd(&self->base.bus, &cmd, 1);
// }

// static void __ssd1309_init_hw(ssd1309_t *self) {
//     // display_bus_reset(&self->base.bus);

//     __ssd1309_write_cmd(self, 0xAE); //--turn off oled panel

//     __ssd1309_write_cmd(self, 0x20); // set memory address mode 0 = horizontal, 1 = vertical, 2 = page
//     __ssd1309_write_cmd(self, 0x01); // vertical addressing mode

//     __ssd1309_write_cmd(self, 0x40); // set display start line to 0

//     __ssd1309_write_cmd(self, 0xA8); // set multiplex ratio
//     __ssd1309_write_cmd(self, 0x3F); // Display height - 1

//     __ssd1309_write_cmd(self, 0xD3); // set display offset
//     __ssd1309_write_cmd(self, 0x00); // no offset

//     __ssd1309_write_cmd(self, 0xDA); // set COM (common) pins hardware configuration. Board specific magic number. 
//     __ssd1309_write_cmd(self, 0x12); // 0x02 Works for 128x32, 0x12 Possibly works for 128x64. Other options 0x22, 0x32
    
//     __ssd1309_write_cmd(self, 0xD5); // set display clock divide ratio
//     __ssd1309_write_cmd(self, 0x80); // div ratio of 1, standard freq

//     __ssd1309_write_cmd(self, 0xD9); // set pre-charge period
//     __ssd1309_write_cmd(self, 0x22);

//     __ssd1309_write_cmd(self, 0xDB); // set VCOMH deselect level
//     __ssd1309_write_cmd(self, 0x30); // 0.83xVcc
//     // __ssd1309_write_cmd(self, 0x40);

//     __ssd1309_write_cmd(self, 0x81); // set contrast control
//     __ssd1309_write_cmd(self, 0xff); 
    
//     __ssd1309_write_cmd(self, 0xA4); // set entire display on to follow RAM content
//     __ssd1309_write_cmd(self, 0xA6); // set normal (non-inverted) display
    
//     __ssd1309_write_cmd(self, 0x8D); // set charge pump
//     __ssd1309_write_cmd(self, 0x14); // Vcc internally generated on our board

//     __ssd1309_write_cmd(self, 0x2e | 0x00); // deactivate horizontal scrolling if set. This is necessary as memory writes will corrupt if scrolling was enabled


//     __ssd1309_write_cmd(self, 0x00); //---set low column address
//     __ssd1309_write_cmd(self, 0x10); //---set high column address

//     sleep_ms(200);

//     __ssd1309_write_cmd(self, 0xAF);
// }

// static code_t __ssd1309_set_addr_win(display_t *display, display_dim_t x0, 
//     display_dim_t y0, display_dim_t w, display_dim_t h) {
//     byte_t col_end = x0 + (w - 1);
//     byte_t page_end = y0 + ((h - 1) / 8);
    
//     if (col_end >= display->width || page_end >= display->height) {
//         return CODE_OUT_OF_BOUNDS;
//     }
    
//     ssd1309_t *self = display->impl;
//     display_window_t *win = &display->win;
//     win->colstart = x0;
//     win->rowstart = y0;
//     win->xstart = x0;
//     win->ystart = y0;

//     __ssd1309_write_cmd(self, 0x21); // set column address
//     __ssd1309_write_cmd(self, x0); // start
//     __ssd1309_write_cmd(self, col_end); // end
//     __ssd1309_write_cmd(self, 0x22); // set page address
//     __ssd1309_write_cmd(self, y0); // start
//     __ssd1309_write_cmd(self, page_end); // end
//     __ssd1309_write_cmd(self, 0x40); // set display start line to 0
//     return CODE_SUCCESS;
// }

// // static code_t __ssd1309_create_frame_buf(frame_buf_t *frame_buf, display_t *display, rect2_t rect) {
// //     ssd1309_t *self = display->impl;
// //     return frame_buf_init(frame_buf, display->width, display->height, display->surface.color_mode, display->rotation);
// // }


// void ssd1309_init(ssd1309_t *self, display_dim_t width, display_dim_t height, display_bus_interface_t bus_interface, void *bus_impl, 
//     io_pin_t *dc, io_pin_t *rst) {
    
//     color_modes_t color_modes = {
//         .len = 1,
//         .modes = (color_mode_t[]){
//             COLOR_MODE_MONO
//         }
//     };
    
//     // display_init(&self->base, self, width, height, color_modes, COLOR_MODE_MONO,
//     //     bus_interface, bus_impl, MHZ(1),
//     //     dc, rst,
//     //     __ssd1309_set_addr_win,
//     //     NULL);


//     __ssd1309_init_hw(self);
// }


display_driver_t display_driver_ssd1309 = {
    debug_name_init("ssd1309_driver")
    .width = SSD1309_DRIVER_WIDTH,
    .height = SSD1309_DRIVER_HEIGHT,
    .max_speed_hz = FREQ_MHZ(4),
    .supported_interfaces = {
        .interfaces = (display_bus_interface_t[]){
            DISPLAY_BUS_INTERFACE_PARALLEL6800,
            DISPLAY_BUS_INTERFACE_PARALLEL8080,
            DISPLAY_BUS_INTERFACE_SPI4,
            DISPLAY_BUS_INTERFACE_SPI3,
            DISPLAY_BUS_INTERFACE_I2C
        },
        .len = 5,
    },
    .supported_color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_MONO
        }
    },
    // must match the addressing mode command (0x20) in the init sequence
    .supported_addressing_modes = DISPLAY_ADDRESSING_MODE_ALL,
    .default_addressing_mode = DISPLAY_ADDRESSING_MODE_HORIZONTAL,
    .mode_change = {
        .mode_change_type = DBUS_MODE_CHANGE_TYPE_PIN,
        // D/C low for a command and for its arguments, high for pixel data
        .pins_cad = DBUS_CAD_001,
    },
    .init_seq = __ssd1309_128x64_noname_init_seq,
    .set_addr_win_seq = __ssd1309_set_addr_win_seq,
    // use default sequences for the rest
    .reset_seq = NULL,
    .select_seq = NULL,
    .deselect_seq = NULL,
    .rst_mode = IO_PIN_ACTIVE_LOW,
    .cs_mode = IO_PIN_ACTIVE_LOW,
    .use_seq_for_pin_ops = false,
    .rst_interval_ms = 100,
};

#endif