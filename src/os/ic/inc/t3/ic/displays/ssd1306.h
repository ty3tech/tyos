// https://github.com/afiskon/stm32-ssd1306/tree/master
// supports I2C and 4-wire SPI. 
// It also works with SH1106, SH1107 and SSD1306 which are compatible with ssd1306

#pragma once


#include "t3/ic/displays/display.h"


#if OS_CAPS(IC_DISPLAYS_SSD1306)


#define SSD1306_DRIVER_WIDTH 128
#define SSD1306_DRIVER_HEIGHT 64



// /* more or less generic setup of all these small OLEDs */
static const byte_t __ssd1306_128x64_noname_init_seq[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_C(0x0ae),		                /* display off */
    DBUS_CA(0x0d5, 0x080),		/* clock divide ratio (0x00=1) and oscillator frequency (0x8) */
    DBUS_CA(0x0a8, 0x03f),		/* multiplex ratio */
    DBUS_CA(0x0d3, 0x000),		/* display offset */
    DBUS_C(0x040),		                /* set display start line to 0 */
    DBUS_CA(0x08d, 0x014),		/* [2] charge pump setting (p62): 0x014 enable, 0x010 disable, SSD1306 only, should be removed for SH1106 */
    DBUS_CA(0x020, 0x000),		/* horizontal addressing mode */
    
    DBUS_C(0x0a0),				/* segment remap a0/a1*/
    DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    // Flipmode
    // DBUS_C(0x0a0),				/* segment remap a0/a1*/
    // DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    
    DBUS_CA(0x0da, 0x012),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */

    DBUS_CA(0x081, 0x0cf), 		/* [2] set contrast control */
    DBUS_CA(0x0d9, 0x0f1), 		/* [2] pre-charge period 0x022/f1*/
    DBUS_CA(0x0db, 0x040), 		/* vcomh deselect level */  
    // if vcomh is 0, then this will give the biggest range for contrast control issue #98
    // restored the old values for the noname constructor, because vcomh=0 will not work for all OLEDs, #116
    
    DBUS_C(0x02e),				/* Deactivate scroll */ 
    DBUS_C(0x0a4),				/* output ram to display */
    DBUS_C(0x0a6),				/* none inverted normal display mode */
    
    DBUS_C(0x02e),				/* Deactivate scroll */ 
    DBUS_C(0x0a4),				/* output ram to display */
    DBUS_C(0x0a6),				/* none inverted normal display mode */
        
    //   DBUS_END_SEQ(),             	/* disable chip */
    DBUS_END_SEQ()             			/* end of sequence */
};



static const byte_t __ssd1306_set_addr_win_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_CIVA(0x21, 0, 2), // set column address
    DBUS_CIVA(0x22, 2, 2), // set page address
    DBUS_C(0x40), // set display start line to 0

    DBUS_END_SEQ()             			
};

display_driver_t display_driver_ssd1306 = {
    debug_name_init("ssd1306_driver"),
    .width = SSD1306_DRIVER_WIDTH,
    .height = SSD1306_DRIVER_HEIGHT,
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
    .max_speed_hz = FREQ_KHZ(400),
    .supported_color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_MONO
        }
    },
    .init_seq = __ssd1306_128x64_noname_init_seq,
    .set_addr_win_seq = __ssd1306_set_addr_win_seq,
    // use default sequences for the rest
    .reset_seq = NULL,
    .cmd_mode_seq = NULL,
    .select_seq = NULL,
    .deselect_seq = NULL,
    .data_mode_seq = NULL,
    .cmd_mode = IO_PIN_ACTIVE_LOW,
    .rst_mode = IO_PIN_ACTIVE_LOW,
    .cs_mode = IO_PIN_ACTIVE_LOW,
    .dbus_cad = DBUS_CAD_011,
    .use_seq_for_pin_ops = false,
    .rst_interval_ms = 200,
};

#endif