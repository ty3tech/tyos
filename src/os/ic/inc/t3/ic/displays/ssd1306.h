// https://github.com/afiskon/stm32-ssd1306/tree/master
// supports I2C and 4-wire SPI. 
// It also works with SH1106, SH1107 and SSD1306 which are compatible with ssd1306

#pragma once


#include "t3/ic/displays/display.h"


#if OS_CAPS(IC_DISPLAYS_SSD1306)


#define SSD1306_DRIVER_WIDTH 128
#define SSD1306_DRIVER_HEIGHT 64



// +---------------------------+
// |      Software Reset       |  // not tested yet, @source https://github.com/SmingHub/Sming/issues/501
// +---------------------------+
// |           0xE4            |
// +---------------------------+
//              ||
// +---------------------------+
// |        DISPLAY OFF        |
// +---------------------------+
// |           0xAE            |
// +---------------------------+
//              ||
// +---------------------------+
// |       Set MUX Ratio       |
// +---------------------------+
// |           0xA8            |
// |           0x3F            |
// +---------------------------+
//              ||
// +---------------------------+
// |   Set Memory Addr  Mode   |
// +---------------------------+
// |           0x20            |
// |           0x00            |
// +---------------------------+
//              ||
// +---------------------------+
// |      Set Start Line       |
// +---------------------------+
// |           0x40            |
// +---------------------------+
//              ||
// +---------------------------+
// |    Set Display Offset     |
// +---------------------------+
// |           0xD3            |
// |           0x00            |
// +---------------------------+
//              ||
// +---------------------------+
// |     Set Segment Remap     |
// +---------------------------+
// |       0xA0 or 0xA1        |
// +---------------------------+
//              ||
// +---------------------------+
// |   Set COM Output Scan     |
// |        Direction          |
// +---------------------------+
// |       0xC0 or 0xC8        |
// +---------------------------+
//              ||
// +---------------------------+
// |   Set COM Pins hardware   |
// |       configuration       |
// +---------------------------+
// |           0xDA            |
// |      0x12 for 128x64      |
// |      0x02 for 128x32      |
// +---------------------------+
//              ||
// +---------------------------+
// |   Set Contrast Control    |
// +---------------------------+
// |           0x81            |
// |           0x7F            |
// +---------------------------+
//              ||
// +---------------------------+
// | Disable Entire Display On |
// +---------------------------+
// |           0xA4            |
// +---------------------------+
//              ||
// +---------------------------+
// |    Set Normal Display     |
// +---------------------------+
// |           0xA6            |
// +---------------------------+
//              ||
// +---------------------------+
// |  Set OSC Frequency Fosc   |
// +---------------------------+
// |           0xD5            |
// |           0x80            |
// +---------------------------+
//              ||
// +---------------------------+
// |     Enable charge pump    |
// |         regulator         |
// +---------------------------+
// |           0x8D            |
// |           0x14            |
// +---------------------------+
//              ||
// +---------------------------+
// |     Deactivate Scroll     |
// +---------------------------+
// |           0x2E            |
// +---------------------------+
//              ||
// +---------------------------+
// |        Display On         |
// +---------------------------+
// |           0xAF            |
// +---------------------------+



static const byte_t __ssd1306_cmd_mode_seq[] = {
    DBUS_BEGIN_SEQ(),
    DBUS_R(0x00),
    DBUS_END_SEQ()             			
};


static const byte_t __ssd1306_data_mode_seq[] = {
    DBUS_BEGIN_SEQ(),
    DBUS_R(0x40),
    DBUS_END_SEQ()             			
};


static const byte_t __ssd1306_set_addr_win_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_CIVA(0x21, 0, 2), // set column address
    DBUS_CIVA(0x22, 2, 2), // set page address
    // DBUS_R(0x40), // set data mode

    DBUS_END_SEQ()             			
};

extern display_driver_t display_driver_ssd1306;


code_t ssd1306_init_i2c(display_t *self, i2c_slave_t *i2c_slave, display_config_t *params);


#endif