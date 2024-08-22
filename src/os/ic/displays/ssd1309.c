#include "t3/ic/displays/ssd1309.h"
#include "t3/ic/displays/frame_buf.h"



static void __ssd1309_write_cmd(ssd1309_t *self, uint8_t cmd) {
    display_bus_write_cmd(&self->base.bus, &cmd, 1);
}

static void __ssd1309_init_hw(ssd1309_t *self) {
    display_bus_reset(&self->base.bus);

    __ssd1309_write_cmd(self, 0xAE); //--turn off oled panel

    __ssd1309_write_cmd(self, 0x00); //---set low column address
    __ssd1309_write_cmd(self, 0x10); //---set high column address
    
    __ssd1309_write_cmd(self, 0x20);
    __ssd1309_write_cmd(self, 0x01); // vertical addressing mode
        
    // __ssd1309_write_cmd(self, 0xFF); // ???
    
    __ssd1309_write_cmd(self, 0xA6);
    
    __ssd1309_write_cmd(self, 0xA8); 
    __ssd1309_write_cmd(self, 0x3F);
    
    __ssd1309_write_cmd(self, 0xD3);
    __ssd1309_write_cmd(self, 0x00);
    
    __ssd1309_write_cmd(self, 0xD5);
    __ssd1309_write_cmd(self, 0x80);
    
    __ssd1309_write_cmd(self, 0xD9);
    __ssd1309_write_cmd(self, 0x22);

    __ssd1309_write_cmd(self, 0xDA);
    __ssd1309_write_cmd(self, 0x12);
    
    __ssd1309_write_cmd(self, 0xDB);
    __ssd1309_write_cmd(self, 0x40);

    sleep_ms(200);

    __ssd1309_write_cmd(self, 0xAF);
}

static code_t __ssd1309_set_addr_win(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h) {
    byte_t col_end = x0 + (w - 1);
    byte_t page_end = y0 + ((h - 1) / 8);
    
    if (col_end >= display->width || page_end >= display->height) {
        return CODE_OUT_OF_BOUNDS;
    }
    
    ssd1309_t *self = display->impl;
    display_window_t *win = &display->win;
    win->colstart = x0;
    win->rowstart = y0;
    win->xstart = x0;
    win->ystart = y0;

    __ssd1309_write_cmd(self, 0x21); // set column address
    __ssd1309_write_cmd(self, x0); // start
    __ssd1309_write_cmd(self, col_end); // end
    __ssd1309_write_cmd(self, 0x22); // set page address
    __ssd1309_write_cmd(self, y0); // start
    __ssd1309_write_cmd(self, page_end); // end
    return CODE_SUCCESS;
}

// static code_t __ssd1309_create_frame_buf(frame_buf_t *frame_buf, display_t *display, rect2_t rect) {
//     ssd1309_t *self = display->impl;
//     return frame_buf_init(frame_buf, display->width, display->height, display->surface.color_mode, display->rotation);
// }


void ssd1309_init(ssd1309_t *self, display_dim_t width, display_dim_t height, display_bus_interface_t bus_interface, void *bus_impl, 
    io_pin_t *dc, io_pin_t *rst) {
    
    color_modes_t color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_MONO
        }
    };
    
    display_init(&self->base, self, width, height, color_modes, COLOR_MODE_MONO,
        bus_interface, bus_impl, dc, rst,
        __ssd1309_set_addr_win,
        NULL);


    __ssd1309_init_hw(self);
}
