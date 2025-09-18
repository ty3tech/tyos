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


static const byte_t __ssd1306_128x64_noname_init_seq_cpy[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_C(0xae),              /* display off */
    DBUS_CA(0xd5, 0x80),		/* clock divide ratio (0x0=1) and oscillator frequency (0x8) */
    DBUS_CA(0xa8, 0x3f),		/* multiplex ratio: self.height - 1 */
    DBUS_CA(0xd3, 0x00),		/* display offset */
    DBUS_C(0x40),		                /* set display start line to 0 */
    DBUS_CA(0x8d, 0x14),		/* [2] charge pump setting (p62): 0x14 enable, 0x10 disable, SSD1306 only, should be removed for SH1106 */
    DBUS_C(0xa0),				/* segment remap a0/a1*/
    DBUS_C(0xc0 | 0x00),				/* c0: scan dir normal, c8: reverse */
    DBUS_CA(0xda, 0x12),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */
    DBUS_CA(0x81, 0xff), 		/* [2] set contrast control */
    DBUS_CA(0xd9, 0xf1), 		/* [2] pre-charge period 0x22/f1*/
    DBUS_CA(0xdb, 0x30), 		/* vcomh deselect level */  
    DBUS_C(0xa4),				/* output ram to display */
    DBUS_C(0xa6),				/* none inverted normal display mode */
    DBUS_C(0xaf),		                /* display on */
    DBUS_CA(0x20, 0x00),		/* horizontal addressing mode */




    // DBUS_CA(0xad, 0x30),		/* [2] charge pump setting (p62): 0x14 enable, 0x10 disable, SSD1306 only, should be removed for SH1106 */



    // DBUS_C(0x02e),				/* Deactivate scroll */ 



    // DBUS_DLY(100),                       /* delay 100ms */
    
    // Flipmode
    // DBUS_C(0x0a0),				/* segment remap a0/a1*/
    // DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    

    // if vcomh is 0, then this will give the biggest range for contrast control issue #98
    // restored the old values for the noname constructor, because vcomh=0 will not work for all OLEDs, #116
    
    // DBUS_C(0x02e),				/* Deactivate scroll */ 
    
    // DBUS_C(0x0a4),				/* output ram to display */
    // DBUS_C(0x0a6),				/* none inverted normal display mode */
        

    //   DBUS_END_SEQ(),             	/* disable chip */
    DBUS_END_SEQ()             			/* end of sequence */
};


static const byte_t __ssd1306_128x64_noname_init_seq[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_DLY(100),                       /* delay 100ms */
    DBUS_C(0xe4),				
    DBUS_C(0xae),              /* display off */
    DBUS_CA(0xa8, 0x3f),		/* multiplex ratio: self.height - 1 */
    DBUS_CA(0x20, 0x00),		/* horizontal addressing mode */
    DBUS_C(0x40),		                /* set display start line to 0 */
    DBUS_CA(0xd3, 0x00),		/* display offset */
    DBUS_C(0xa0),				/* segment remap a0/a1*/
    DBUS_C(0xc0),				/* c0: scan dir normal, c8: reverse */
    DBUS_CA(0xda, 0x12),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */
    DBUS_CA(0x81, 0x7f), 		/* [2] set contrast control */
    DBUS_C(0xa4),				/* output ram to display */
    DBUS_C(0xa6),				/* none inverted normal display mode */
    DBUS_CA(0xd5, 0x80),		/* clock divide ratio (0x0=1) and oscillator frequency (0x8) */
    DBUS_CA(0x8d, 0x14),		/* [2] charge pump setting (p62): 0x14 enable, 0x10 disable, SSD1306 only, should be removed for SH1106 */
    DBUS_C(0x02e),				/* Deactivate scroll */ 
    DBUS_C(0xaf),		                /* display on */



    // DBUS_DLY(100),                       /* delay 100ms */
    // DBUS_CA(0xd9, 0xf1), 		/* [2] pre-charge period 0x22/f1*/
    // DBUS_CA(0xdb, 0x30), 		/* vcomh deselect level */  
    
    // Flipmode
    // DBUS_C(0x0a0),				/* segment remap a0/a1*/
    // DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    

    // if vcomh is 0, then this will give the biggest range for contrast control issue #98
    // restored the old values for the noname constructor, because vcomh=0 will not work for all OLEDs, #116
    
    // DBUS_C(0x02e),				/* Deactivate scroll */ 
    
    // DBUS_C(0x0a4),				/* output ram to display */
    // DBUS_C(0x0a6),				/* none inverted normal display mode */
        

    //   DBUS_END_SEQ(),             	/* disable chip */
    DBUS_END_SEQ()             			/* end of sequence */
};


// /* more or less generic setup of all these small OLEDs */
static const byte_t __ssd1306_128x64_noname_init_seq_old[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_DLY(100),                       /* delay 100ms */
    DBUS_C(0x0e4),				
    DBUS_C(0x0ae),		                /* display off */
    DBUS_DLY(100),                       /* delay 100ms */
    DBUS_CA(0x020, 0x000),		/* horizontal addressing mode */
    DBUS_C(0x040),		                /* set display start line to 0 */
    DBUS_C(0x0a0),				/* segment remap a0/a1*/
    DBUS_CA(0x0a8, 0x03f),		/* multiplex ratio: self.height - 1 */
    DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    DBUS_CA(0x0d3, 0x000),		/* display offset */
    DBUS_CA(0x0da, 0x012),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */
    DBUS_CA(0x0d5, 0x080),		/* clock divide ratio (0x00=1) and oscillator frequency (0x8) */
    DBUS_CA(0x0d9, 0x0f1), 		/* [2] pre-charge period 0x022/f1*/
    DBUS_CA(0x0db, 0x030), 		/* vcomh deselect level */  
    DBUS_CA(0x081, 0x0ff), 		/* [2] set contrast control */
    DBUS_C(0x0a4),				/* output ram to display */
    DBUS_C(0x0a6),				/* none inverted normal display mode */
    DBUS_CA(0x08d, 0x014),		/* [2] charge pump setting (p62): 0x014 enable, 0x010 disable, SSD1306 only, should be removed for SH1106 */
    DBUS_C(0x0af),		                /* display on */
    
    // Flipmode
    // DBUS_C(0x0a0),				/* segment remap a0/a1*/
    // DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    

    // if vcomh is 0, then this will give the biggest range for contrast control issue #98
    // restored the old values for the noname constructor, because vcomh=0 will not work for all OLEDs, #116
    
    // DBUS_C(0x02e),				/* Deactivate scroll */ 
    
    // DBUS_C(0x02e),				/* Deactivate scroll */ 
    // DBUS_C(0x0a4),				/* output ram to display */
    // DBUS_C(0x0a6),				/* none inverted normal display mode */
        

    //   DBUS_END_SEQ(),             	/* disable chip */
    DBUS_END_SEQ()             			/* end of sequence */
};


static const byte_t __ssd1306_128x64_noname_init_seq_ext_vcc[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_DLY(100),                       /* delay 100ms */
    DBUS_C(0x0e4),				
    DBUS_C(0x0ae),		                /* display off */
    DBUS_DLY(100),                       /* delay 100ms */
    DBUS_CA(0x020, 0x000),		/* horizontal addressing mode */
    DBUS_C(0x040),		                /* set display start line to 0 */
    DBUS_C(0x0a0),				/* segment remap a0/a1*/
    DBUS_CA(0x0a8, 0x03f),		/* multiplex ratio: self.height - 1 */
    DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    DBUS_CA(0x0d3, 0x000),		/* display offset */
    DBUS_CA(0x0da, 0x012),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */
    DBUS_CA(0x0d5, 0x080),		/* clock divide ratio (0x00=1) and oscillator frequency (0x8) */
    DBUS_CA(0x0d9, 0x022), 		/* [2] pre-charge period 0x022/f1*/
    DBUS_CA(0x0db, 0x030), 		/* vcomh deselect level */  
    DBUS_CA(0x081, 0x0ff), 		/* [2] set contrast control */
    DBUS_C(0x0a4),				/* output ram to display */
    DBUS_C(0x0a6),				/* none inverted normal display mode */
    DBUS_CA(0x08d, 0x10),		/* [2] charge pump setting (p62): 0x014 enable, 0x010 disable, SSD1306 only, should be removed for SH1106 */
    DBUS_C(0x0af),		                /* display on */
    
    // Flipmode
    // DBUS_C(0x0a0),				/* segment remap a0/a1*/
    // DBUS_C(0x0c0),				/* c0: scan dir normal, c8: reverse */
    

    // if vcomh is 0, then this will give the biggest range for contrast control issue #98
    // restored the old values for the noname constructor, because vcomh=0 will not work for all OLEDs, #116
    
    // DBUS_C(0x02e),				/* Deactivate scroll */ 
    
    // DBUS_C(0x02e),				/* Deactivate scroll */ 
    // DBUS_C(0x0a4),				/* output ram to display */
    // DBUS_C(0x0a6),				/* none inverted normal display mode */
        

    //   DBUS_END_SEQ(),             	/* disable chip */
    DBUS_END_SEQ()             			/* end of sequence */
};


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
    DBUS_C(0x40), // set display start line to 0

    DBUS_END_SEQ()             			
};

display_driver_t display_driver_ssd1306 = {
    debug_name_init("ssd1306_driver")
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
    .mode_change = {
        .mode_change_type = DBUS_MODE_CHANGE_TYPE_BYTE,
        .bytes = {
            .cmd_mode_byte = 0x00,
            .args_mode_byte = NULLABLE(uint8, 0x00),
            .data_mode_byte = 0x40,
        }
    },
    .init_seq = __ssd1306_128x64_noname_init_seq_cpy,
    .set_addr_win_seq = __ssd1306_set_addr_win_seq,
    // use default sequences for the rest
    .reset_seq = NULL,
    // .cmd_mode_seq = __ssd1306_cmd_mode_seq,
    .select_seq = NULL,
    .deselect_seq = NULL,
    // .data_mode_seq = __ssd1306_data_mode_seq,
    // .cmd_mode = IO_PIN_ACTIVE_LOW,
    // .rst_mode = IO_PIN_ACTIVE_LOW,
    // .cs_mode = IO_PIN_ACTIVE_LOW,
    // .dbus_cad = DBUS_CAD_011,
    .use_seq_for_pin_ops = true,
    .rst_interval_ms = 200,
    // .serial_config = {
    //     .baudrate = FREQ_KHZ(100),
    //     .data_bits = SERIAL_DATABITS_8,
    //     .stop_bits = SERIAL_STOP_BITS_1,
    //     .parity = SERIAL_PARITY_NONE
    // }
};

#endif