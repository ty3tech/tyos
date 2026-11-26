#pragma once


#include "t3/core.h"
#include "t3/math.h"
#include "t3/math2d.h"
#include "t3/gui/drawing.h"


typedef struct __display display_t;
typedef struct __frame_buf frame_buf_t;

typedef uint16_t display_dim_t;

typedef const byte_t *display_bus_seq_t;

#define DISPLAY_INIT_ARGS_LEN 16


/*
    NOTES ON SERIAL DISPLAY INTERFACES

Command write mode:
    The write mode of the interface means the micro controller writes commands and data to the LCD driver.
    3-lines serial data packet contains a control bit D/CX and a transmission byte. In 4-lines serial interface, data
    packet contains just transmission byte and control bit D/CX is transferred by the D/CX pin. If D/CX is “low”, the
    transmission byte is interpreted as a command byte. If D/CX is “high”, the transmission byte is stored in the
    display data RAM (memory write command), or command register as parameter.
    Any instruction can be sent in any order to the driver. The MSB is transmitted first. The serial interface is
    initialized when CSX is high. In this state, SCL clock pulse or SDA data have no effect. A falling edge on CSX
    enables the serial interface and indicates the start of data transmission.

    When CSX is “high”, SCL clock is ignored. During the high period of CSX the serial interface is initialized.
    At the falling edge of CSX, SCL can be high or low. SDA is sampled at the rising edge of SCL. D/CX indicates
    whether the byte is command (D/CX=’0’) or parameter/RAM data (D/CX=’1’). D/CX is sampled when first
    rising edge of SCL (3-line serial interface) or 8th rising edge of SCL (4-line serial interface). If CSX stays low
    after the last bit of command/data byte, the serial interface expects the D/CX bit (3-line serial interface) or D7
    (4-line serial interface) of the next byte at the next rising edge of SCL..

    CSX c an be "H" between parameter/command and parameter/command SCL, and SDA during 
    CSX="H" is ignored.
    
What this means for display_bus usage:
    If CSX is not held "H" between parameters/commands, the serial interface expects the
    next rising edge of SCL to contain the start of the next byte, and timing requirements
    can be very strict if any logic needs to be performed in-between bytes.
    For this reason, it is recommended to assert CSX high between consecutive 
    parameter/command bytes to ensure proper timing and data integrity. 
    Data bytes should be consecutive and not interrupted by CSX going high to maintain 
    proper timing and data integrity, as DBUS normally writes these continuously.
*/



typedef enum {
    DISPLAY_BUS_INTERFACE_UNKNOWN,
    // 3-Line serial interface with 2 DBUS pins: CS, RST
    // 3-Line serial interface with 2 DBUS pins: CS, RST
    // 3-lines serial data packet contains a control bit D/CX and a transmission byte.
    // If D/CX is “high”, the transmission byte is stored in the
    // display data RAM (memory write command), or command register as parameter.
    DISPLAY_BUS_INTERFACE_SPI3,
    // In 4-lines serial interface, data
    // packet contains just transmission byte and control bit D/CX is transferred by the D/CX pin. If D/CX is “low”, the
    // transmission byte is interpreted as a command byte.
    // If D/CX is “high”, the transmission byte is stored in the
    // display data RAM (memory write command), or command register as parameter.
    DISPLAY_BUS_INTERFACE_SPI4,
    DISPLAY_BUS_INTERFACE_I2C,
    DISPLAY_BUS_INTERFACE_I2C_HS,
    DISPLAY_BUS_INTERFACE_PARALLEL6800,
    DISPLAY_BUS_INTERFACE_PARALLEL8080,
    DISPLAY_BUS_INTERFACE_PARALLEL8080_II,
#if HAL_CAPS(PIO)
    DISPLAY_BUS_INTERFACE_PIO_SPI4,
#endif
    DISPLAY_BUS_INTERFACE_CUSTOM
} display_bus_interface_t;

typedef struct {
    display_bus_interface_t *interfaces;
    len_t len;
} display_bus_interfaces_t;

// defines the D/C pin state for (C)md (A)rg (D)ata bytes of a sequence
typedef enum {
    DBUS_CAD_001 = 0b001,
    DBUS_CAD_011 = 0b011,
    DBUS_CAD_100 = 0b100,
    DBUS_CAD_110 = 0b110,
} dbus_cad_t;

typedef enum {
    DBUS_MODE_CHANGE_TYPE_PIN,
    DBUS_MODE_CHANGE_TYPE_BYTE,
    DBUS_MODE_CHANGE_TYPE_SEQ,
} dbus_mode_change_type_t;

typedef struct {
    dbus_mode_change_type_t mode_change_type;
    union {
        dbus_cad_t pins_cad;
        struct {
            nullable_uint8_t cmd_mode_byte;
            nullable_uint8_t data_mode_byte;
            nullable_uint8_t args_mode_byte;
        } bytes;
        struct {
            display_bus_seq_t cmd_mode_seq;
            display_bus_seq_t data_mode_seq;
            display_bus_seq_t args_mode_seq;
        } seq;
    };
} dbus_mode_change_t;


typedef struct {
    display_dim_t x;
    display_dim_t y;
} px_t;


// TODO: is this indicating the natural orientation of the display? i.e. which axis is larger? 
// or is it indicating the current orientation taking into account rotation?
// because the latter can simply be calculated from the rotation value
typedef enum {
    DISPLAY_ORIENTATION_HORIZONTAL,
    DISPLAY_ORIENTATION_VERTICAL,
} display_orientation_t;

typedef struct {
    
} display_ram_t;