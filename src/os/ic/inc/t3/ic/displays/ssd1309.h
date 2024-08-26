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
static const byte_t __ssd1309_128x64_noname_init_seq[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_C(0x0ae),		                /* display off */
    DBUS_CA(0x0d5, 0x0a0),		/* clock divide ratio (0x00=1) and oscillator frequency (0x8) */
    //DBUS_CA(0x0a8, 0x03f),		/* multiplex ratio */
    DBUS_C(0x040),		        	/* set display start line to 0 */
    DBUS_CA(0x020, 0x002),		/* horizontal addressing mode */
    
    DBUS_C(0x0a1),				/* segment remap a0/a1*/
    DBUS_C(0x0c8),				/* c0: scan dir normal, c8: reverse */
    // Flipmode
    // DBUS_C(0x0a0),				/* segment remap a0/a1*/
    // DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    
    DBUS_CA(0x0da, 0x012),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */

    DBUS_CA(0x081, 0x06f), 		/* [2] set contrast control */
    DBUS_CA(0x0d9, 0x0d3), 		/* [2] pre-charge period 0x022/f1*/
    DBUS_CA(0x0db, 0x020), 		/* vcomh deselect level */  
    // if vcomh is 0, then this will give the biggest range for contrast control issue #98
    // restored the old values for the noname constructor, because vcomh=0 will not work for all OLEDs, #116
    
    DBUS_C(0x02e),				/* Deactivate scroll */ 
    DBUS_C(0x0a4),				/* output ram to display */
    DBUS_C(0x0a6),				/* none inverted normal display mode */
        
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

static const byte_t __ssd1309_set_win_addr_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_C(0x21), // set column address
    DBUS_OP_DATA_ARG, // start
    DBUS_OP_DATA_ARG, // end
    DBUS_C(0x22), // set page address
    DBUS_OP_DATA_ARG, // start
    DBUS_OP_DATA_ARG, // end
    DBUS_C(0x40), // set display start line to 0

    DBUS_END_SEQ()             			
};

display_driver_t display_driver_ssd1309 = {
    .width = SSD1309_DRIVER_WIDTH,
    .height = SSD1309_DRIVER_HEIGHT,
    .bus_interface = DISPLAY_BUS_INTERFACE_SPI4,
    .bus_impl = NULL,
    .max_speed_hz = MHZ(1),
    .supported_color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_MONO
        }
    },
    .init_seq = __ssd1309_128x64_noname_init_seq,
    // .reset_seq = __ssd1309_rst_seq,
    .set_win_addr_seq = __ssd1309_set_win_addr_seq,
    .pins = (io_pin_t*[DBUS_PINS_MAX_COUNT]){0}
};




typedef struct {
    display_t base;
} ssd1309_t;


void ssd1309_init(ssd1309_t *self, display_dim_t width, display_dim_t height, display_bus_interface_t bus_interface, void *bus_impl, 
    io_pin_t *dc, io_pin_t *rst);