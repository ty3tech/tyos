#pragma once


#include "t3/core.h"
#include "t3/math.h"
#include "t3/math2d.h"
#include "t3/gui/drawing.h"


typedef struct __display display_t;
typedef struct __frame_buf frame_buf_t;

typedef uint16_t display_dim_t;

typedef const byte_t *display_bus_seq_t;

typedef enum {
    DISPLAY_BUS_INTERFACE_UNKNOWN,
    DISPLAY_BUS_INTERFACE_SPI4,
    DISPLAY_BUS_INTERFACE_SPI3,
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