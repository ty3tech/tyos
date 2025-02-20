// https://github.com/afiskon/stm32-ssd1309/tree/master
// supports I2C and 4-wire SPI. 
// It also works with SH1106, SH1107 and SSD1309 which are compatible with ssd1309

#pragma once


#include "t3/ic/displays/display.h"


#if OS_CAPS(IC_DISPLAYS_SSD1309)


#define SSD1309_DRIVER_WIDTH 128
#define SSD1309_DRIVER_HEIGHT 64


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

static const byte_t __ssd1309_normal_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_C(0xA6), // set inverse display

    DBUS_END_SEQ()
};

static const byte_t __ssd1309_invert_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_C(0xA7), // set inverse display

    DBUS_END_SEQ()
};

static const byte_t __ssd1309_set_addr_win_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_CIVA(0x21, 0, 2), // set column address
    DBUS_CIVA(0x22, 2, 2), // set page address

    DBUS_END_SEQ()             			
};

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

#endif