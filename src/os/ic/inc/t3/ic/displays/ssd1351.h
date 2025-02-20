#pragma once


#include "t3/ic/displays/display.h"


#if OS_CAPS(IC_DISPLAYS_SSD1351)


#define SSD1351_DRIVER_WIDTH 128
#define SSD1351_DRIVER_HEIGHT 128


static const byte_t __ssd1351_std_init_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_CA(0xfd, 0x12), // unlock driver
    DBUS_CA(0xfd, 0xb1), // unlock driver
    DBUS_C(0xa4), // display off
    DBUS_C(0xae), // sleep mode on
    DBUS_C(0xa4), // display off
    DBUS_C(0xae),  // sleep mode on
    // DBUS_CAA(0x15, 0x00, 0x7f),  // set column address
    // DBUS_CAA(0x75, 0x00, 0x7f),  // set row address
    DBUS_CAAA(0xb2, 0xa4, 0x00, 0x00),  // display enhancement
    DBUS_CA(0xb3, 0xF0),  // set dclk
    DBUS_CA(0xca, 0x7f),  // set multiplex ratio
    // DBUS_CA(0xa0, 0x24),  // segment remap
    DBUS_CA(0xa0, 0b00100010),  // segment remap
    DBUS_CA(0xa1, 0x40),  // start line
    DBUS_CA(0xa2, 0x40),  // display offset
    // DBUS_CA(0xb5, 0x00);  // set gpio
    DBUS_CA(0xab, 0x01),  // function select
    DBUS_CA(0xb1, 0x32),  // set phase length / precharge
    DBUS_CA(0xbb, 0x1f),  // set precharge level
    DBUS_CA(0xbe, 0x05),  // vcomm-h level
    DBUS_C(0xa6),    // display on - normal
    DBUS_CAAA(0xc1, 0xff, 0xff, 0xff),  // set color contrast control
    // DBUS_CAAA(0xc1, 0x8a, 0x51, 0x8a),  // set color contrast control
    DBUS_CA(0xc7, 0x0f),  // set master contrast control
    DBUS_CAAA(0xb4, 0xa0, 0xb5, 0x55),  // set VSL segment low voltage
    DBUS_CA(0xb6, 0x01),  // set precharge 2
    // DBUS_C(0xa5); // display on - GS63
    // DBUS_C(0xa6);    // display on - normal
    // DBUS_C(0xa7);    // display on - inverse
    DBUS_DLY(200),
    DBUS_C(0xaf), // sleep mode off

    DBUS_END_SEQ()
};

static const byte_t __ssd1351_set_addr_win_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_CIVA(0x15, 0, 2),
    // DBUS_IVA(0, 2),
    // DBUS_OP_DATA_ARG,
    // DBUS_OP_DATA_ARG,
    DBUS_CIVA(0x75, 2, 2),
    // DBUS_IVA(2, 2),
    // DBUS_OP_DATA_ARG,
    // DBUS_OP_DATA_ARG,
    DBUS_C(0x5c),

    DBUS_END_SEQ()
};

display_driver_t display_driver_ssd1351 = {
    debug_name_init("ssd1351_driver"),
    .width = SSD1351_DRIVER_WIDTH,
    .height = SSD1351_DRIVER_HEIGHT,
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
    .max_speed_hz = FREQ_MHZ(10),
    .supported_color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_RGB565,
            COLOR_MODE_RGB444,
            COLOR_MODE_RGB666
        }
    },
    .default_color_mode = COLOR_MODE_RGB565,
    .init_seq = __ssd1351_std_init_seq,
    .set_addr_win_seq = __ssd1351_set_addr_win_seq,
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