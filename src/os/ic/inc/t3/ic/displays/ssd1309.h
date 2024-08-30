// https://github.com/afiskon/stm32-ssd1309/tree/master
// supports I2C and 4-wire SPI. 
// It also works with SH1106, SH1107 and SSD1309 which are compatible with ssd1309

#pragma once


#include "t3/ic/displays/display.h"


#define SSD1309_DRIVER_WIDTH 128
#define SSD1309_DRIVER_HEIGHT 64

// #define SSD1351_CS_ACTIVE 0
// #define SSD1351_CS_INACTIVE 1
// #define SSD1351_RST_ACTIVE 0
// #define SSD1351_RST_INACTIVE 1
// #define SSD1351_CMD_MODE 0
// #define SSD1351_DATA_MODE 1



// /* more or less generic setup of all these small OLEDs */
// static const byte_t __ssd1309_128x64_noname_init_seq[] = {
//     DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
//     DBUS_C(0x0ae),		                /* display off */
//     DBUS_CA(0x0d5, 0x0a0),		/* clock divide ratio (0x00=1) and oscillator frequency (0x8) */
//     //DBUS_CA(0x0a8, 0x03f),		/* multiplex ratio */
//     DBUS_C(0x040),		        	/* set display start line to 0 */
//     DBUS_CA(0x020, 0x002),		/* horizontal addressing mode */
    
//     DBUS_C(0x0a1),				/* segment remap a0/a1*/
//     DBUS_C(0x0c8),				/* c0: scan dir normal, c8: reverse */
//     // Flipmode
//     // DBUS_C(0x0a0),				/* segment remap a0/a1*/
//     // DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    
//     DBUS_CA(0x0da, 0x012),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */

//     DBUS_CA(0x081, 0x06f), 		/* [2] set contrast control */
//     DBUS_CA(0x0d9, 0x0d3), 		/* [2] pre-charge period 0x022/f1*/
//     DBUS_CA(0x0db, 0x020), 		/* vcomh deselect level */  
//     // if vcomh is 0, then this will give the biggest range for contrast control issue #98
//     // restored the old values for the noname constructor, because vcomh=0 will not work for all OLEDs, #116
    
//     DBUS_C(0x02e),				/* Deactivate scroll */ 
//     DBUS_C(0x0a4),				/* output ram to display */
//     DBUS_C(0x0a6),				/* none inverted normal display mode */
        
//     //   DBUS_END_SEQ(),             	/* disable chip */
//     DBUS_END_SEQ()             			/* end of sequence */
// };

// static const byte_t __ssd1309_128x64_noname_init_seq[] = {
//     DBUS_C(0xAE), //--turn off oled panel

//     DBUS_CA(0x00, 0x10), //---set low column address
//     // DBUS_C(0x10), //---set high column address
    
//     DBUS_CA(0x20, 0x01),
//     // DBUS_C(0x01), // vertical addressing mode
        
//     // DBUS_C(0xFF), // ???
    
//     DBUS_C(0xA6),
    
//     DBUS_CA(0xA8, 0x3F), 
//     // DBUS_C(0x3F),
    
//     DBUS_CA(0xD3, 0x00),
//     // DBUS_C(0x00),
    
//     DBUS_CA(0xD5, 0x80),
//     // DBUS_C(0x80),
    
//     DBUS_CA(0xD9, 0x22),
//     // DBUS_C(0x22),

//     DBUS_CA(0xDA, 0x12),
//     // DBUS_C(0x12),
    
//     DBUS_CA(0xDB, 0x40),
//     // DBUS_C(0x40),

//     DBUS_DLY(200),

//     DBUS_C(0xAF),
// };

static const byte_t __ssd1309_128x64_noname_init_seq[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_C(0xAE), //--turn off oled panel
    DBUS_C(0xa5),

    DBUS_CA(0xD5, 0xa0), // set clk div / osc freq
    // DBUS_C(0x80),

    // DBUS_CA(0xA8, 0x3F), // set mux ratio 
    // DBUS_C(0x3F),

    DBUS_C(0x00), //---set low column address
    DBUS_C(0x10), //---set high column address
    
    DBUS_C(0x40), // set display start line to 0
    DBUS_CA(0x20, 0x01), // vertical addressing mode
    // DBUS_C(0x01), // vertical addressing mode

    
    DBUS_C(0xa1), // col 0 == seg 0
    DBUS_C(0xc8), // Scan from COM0 to COM[N –1] 
    
    // DBUS_C(0xb0), // set page start address
        
    // DBUS_C(0xFF), // ???
    
    // DBUS_C(0xA0), // segment remap
    
    // DBUS_CA(0xD3, 0x00), // set display offset
    // DBUS_C(0x00),

    DBUS_CA(0xDA, 0x12), // SET COM PINS HARDWARE CONFIGURATION
    // DBUS_C(0x12),

    // DBUS_C(0x081, 0x06), 		/* [2] set contrast control */

    DBUS_CA(0xD9, 0xd3), // set pre-charge period
    // DBUS_C(0x22),
    
    DBUS_CA(0xDB, 0x20), // SET VCOMH DESELECT LEVEL
    // DBUS_C(0x40),

    // DBUS_DLY(200),
    DBUS_C(0x02e),				/* Deactivate scroll */ 
    DBUS_C(0x0a4),				/* output ram to display */

    DBUS_C(0xA6), // set normal display

    DBUS_C(0xAF), // display on
        
    //   DBUS_END_SEQ(),             	/* disable chip */
    DBUS_END_SEQ()             			/* end of sequence */
};

// static const byte_t __ssd1309_rst_seq[] = {
//     DBUS_BEGIN_SEQ(),

//     DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_INACTIVE), // rst high
//     DBUS_DLY(200),
//     DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_ACTIVE), // rst high
//     DBUS_DLY(200),
//     DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_INACTIVE), // rst high
//     DBUS_DLY(200),
    
//     DBUS_END_SEQ()             			/* end of sequence */
// };

static const byte_t __ssd1309_set_addr_win_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_CIVA(0x21, 0, 2), // set column address
    // DBUS_IVA(0, 2),
    // DBUS_OP_DATA_ARG, // start
    // DBUS_OP_DATA_ARG, // end
    DBUS_CIVA(0x22, 2, 2), // set page address
    // DBUS_IVA(2, 2),
    // DBUS_OP_DATA_ARG, // start
    // DBUS_OP_DATA_ARG, // end
    // DBUS_C(0x40), // set display start line to 0

    DBUS_END_SEQ()             			
};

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

display_driver_t display_driver_ssd1309 = {
    debug_name_init("ssd1309_driver"),
    .width = SSD1309_DRIVER_WIDTH,
    .height = SSD1309_DRIVER_HEIGHT,
    .max_speed_hz = FREQ_MHZ(4),
    .supported_color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_MONO
        }
    },
    .init_seq = __ssd1309_128x64_noname_init_seq,
    .set_addr_win_seq = __ssd1309_set_addr_win_seq,
    // use default sequences for the rest
    .reset_seq = NULL,
    .cmd_mode_seq = NULL,
    .select_seq = NULL,
    .deselect_seq = NULL,
    .data_mode_seq = NULL,
    .cmd_mode = IO_PIN_ACTIVE_LOW,
    .rst_mode = IO_PIN_ACTIVE_LOW,
    .cs_mode = IO_PIN_ACTIVE_LOW,
    .dbus_cad = DBUS_CAD_001,
    .use_seq_for_pin_ops = false,
    .rst_interval_ms = 100,
};




// typedef struct {
//     display_t base;
// } ssd1309_t;


void ssd1309_init(display_t *self, display_dim_t width, display_dim_t height, display_bus_interface_t bus_interface, void *bus_impl, 
    io_pin_t *dc, io_pin_t *rst) {

    }