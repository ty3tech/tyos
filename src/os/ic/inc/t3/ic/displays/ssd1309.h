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
    // horizontal addressing mode. must match default_addressing_mode in the driver:
    // the frame buffer lays its bytes out for the mode the display reports
    DBUS_CA(0x20, 0x00),

    
    DBUS_C(0xa1), // col 0 == seg 0
    DBUS_C(0xc8), // Scan from COM0 to COM[N –1] 
    
    // DBUS_C(0xb0), // set page start address
        
    // DBUS_C(0xFF), // ???
    
    // DBUS_C(0xA0), // segment remap
    
    // DBUS_CA(0xD3, 0x00), // set display offset
    // DBUS_C(0x00),

    DBUS_CA(0xDA, 0x12), // SET COM PINS HARDWARE CONFIGURATION
    // DBUS_C(0x12),

    // contrast (0x00 to 0xff, reset value 0x7f)
    DBUS_CA(0x81, 0xff),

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

extern display_driver_t display_driver_ssd1309;


#endif