#pragma once


#include "t3/ic/displays/core.h"
#include "t3/core/time.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"
#include "t3/hal/dma.h"


#if OS_CAPS(IC_DISPLAYS)


typedef enum {
    DBUS_OP_UNKNOWN,
    DBUS_OP_BEGIN_SEQ,
    DBUS_OP_END_SEQ,
    // write raw byte(s) to interface without changing modes
    DBUS_OP_RAW,
    DBUS_OP_CMD,
    DBUS_OP_DATA,
    DBUS_OP_VDATA,
    DBUS_OP_ARG,
    DBUS_OP_VARGS,
    DBUS_OP_IN_ARG,
    DBUS_OP_IN_VARGS,
    DBUS_OP_DLY,
    DBUS_OP_DLY_IV,
    DBUS_OP_PIN_HIGH,
    DBUS_OP_PIN_LOW,
    DBUS_OP_PIN_ACTIVE,
    DBUS_OP_PIN_INACTIVE,
    DBUS_OP_RUN_SEQ,
} dbus_op_t;

// #define DBUS_C(cmd) (DBUS_OP_CMD), (cmd)
// #define DBUS_CA(cmd, a0) (DBUS_OP_CMD), (cmd), (DBUS_OP_CMD), (a0)
// #define DBUS_CAA(cmd, a0, a1) (DBUS_OP_CMD), (cmd), (DBUS_OP_CMD), (a0), (DBUS_OP_CMD), (a1)
// #define DBUS_CAAA(cmd, a0, a1, a2) (DBUS_OP_CMD), (cmd), (DBUS_OP_CMD), (a0), (DBUS_OP_CMD), (a1), (DBUS_OP_CMD), (a2)
// #define DBUS_CAAAA(cmd, a0, a1, a2, a3) (DBUS_OP_CMD), (cmd), (DBUS_OP_CMD), (a0), (DBUS_OP_CMD), (a1), (DBUS_OP_CMD), (a2), (DBUS_OP_CMD), (a3)
// #define DBUS_CVA(cmd, nargs, ...) (DBUS_OP_CMD), (cmd), (DBUS_OP_VARGS), (nargs), __VA_ARGS__


// #define DBUS_C(cmd) (DBUS_OP_CMD), (0), (cmd)
// #define DBUS_CA(cmd, a0) (DBUS_OP_CMD), (1), (cmd), (a0)
// #define DBUS_CAA(cmd, a0, a1) (DBUS_OP_CMD), (2), (cmd), (a0), (a1)
// #define DBUS_CAAA(cmd, a0, a1, a2) (DBUS_OP_CMD), (3), (cmd), (a0), (a1), (a2)
// #define DBUS_CAAAA(cmd, a0, a1, a2, a3) (DBUS_OP_CMD), (4), (cmd), (a0), (a1), (a2), (a3)
// #define DBUS_CVA(cmd, nargs, ...) (DBUS_OP_CMD), (nargs), (cmd), __VA_ARGS__

#define DBUS_R(b0) (DBUS_OP_RAW), (b0)
#define DBUS_RR(b0, b1) DBUS_R(b0), DBUS_R(b1)
#define DBUS_RRR(b0, b1, b2) DBUS_R(b0), DBUS_R(b1), DBUS_R(b2)
#define DBUS_RV(nbytes, ...) (DBUS_OP_RAW), (nbytes), __VA_ARGS__

#define DBUS_C(cmd) (DBUS_OP_CMD), (cmd)
#define DBUS_CA(cmd, a0) (DBUS_OP_CMD), (cmd), (DBUS_OP_ARG), (a0)
#define DBUS_CAA(cmd, a0, a1) (DBUS_OP_CMD), (cmd), (DBUS_OP_ARG), (a0), (DBUS_OP_ARG), (a1)
#define DBUS_CAAA(cmd, a0, a1, a2) (DBUS_OP_CMD), (cmd), (DBUS_OP_ARG), (a0), (DBUS_OP_ARG), (a1), (DBUS_OP_ARG), (a2)
#define DBUS_CAAAA(cmd, a0, a1, a2, a3) (DBUS_OP_CMD), (cmd), (DBUS_OP_ARG), (a0), (DBUS_OP_ARG), (a1), (DBUS_OP_ARG), (a2), (DBUS_OP_ARG), (a3)
#define DBUS_CVA(cmd, nargs, ...) (DBUS_OP_CMD), (cmd), (DBUS_OP_VARGS), (nargs), __VA_ARGS__



// single data, written to interface in data_mode
#define DBUS_D1(d0) (DBUS_OP_DATA), (d0)
// double data, written to interface in data_mode
#define DBUS_D2(d0, d1) (DBUS_OP_DATA), (d0), (DBUS_OP_ARG), (d1)
// triple data, written to interface in data_mode
#define DBUS_D3(d0, d1, d2) (DBUS_OP_DATA), (d0), (DBUS_OP_ARG), (d1), (DBUS_OP_ARG), (d2)
// variable data, written to interface in data_mode
#define DBUS_DV(nargs, ...) (DBUS_OP_VDATA), (nargs), __VA_ARGS__

// single arg, written to interface without changing modes
#define DBUS_A(a0) (DBUS_OP_ARG), (a0)
// double arg, written to interface without changing modes
#define DBUS_AA(a0, a1) (DBUS_OP_ARG), (a0), (DBUS_OP_ARG), (a1)
// triple arg, written to interface without changing modes
#define DBUS_AAA(a0, a1, a2) (DBUS_OP_ARG), (a0), (DBUS_OP_ARG), (a1), (DBUS_OP_ARG), (a2)
// variable args, written to interface without changing modes, processed in sequence
#define DBUS_VA(nargs) (DBUS_OP_VARGS), (nargs)

// single input argument supplied by the caller of the sequence, processed by index
#define DBUS_CIA(cmd, iarg) (DBUS_OP_IN_VARGS), (iarg), (1), (cmd)
// variable input arguments supplied by the caller of the sequence, processed in sequence
#define DBUS_CIVA(cmd, start, nargs) (DBUS_OP_IN_VARGS), (start), (nargs), (cmd)

#define DBUS_BEGIN_SEQ() (DBUS_OP_BEGIN_SEQ)
#define DBUS_END_SEQ() (DBUS_OP_END_SEQ)
#define DBUS_DLY(ms) (DBUS_OP_DLY), (ms)
#define DBUS_DLY_IV(ms) (DBUS_OP_DLY), (i)
#define DBUS_PIN_HIGH(pin) (DBUS_OP_PIN_HIGH), (pin)
#define DBUS_PIN_LOW(pin) (DBUS_OP_PIN_LOW), (pin)
#define DBUS_PIN_SET(pin, value) (value ? DBUS_OP_PIN_HIGH : DBUS_OP_PIN_LOW), (pin)
#define DBUS_PIN_ACTIVE(pin) (DBUS_OP_ACTIVE), (pin)
#define DBUS_PIN_INACTIVE(pin) (DBUS_OP_INACTIVE), (pin)
#define DBUS_SEQ(seq_type) (DBUS_OP_RUN_SEQ), (seq_type)

#define DBUS_PINS_RST 0

#define DBUS_PINS_SPI_CS 1

#define DBUS_PINS_SPI4_RST DBUS_PINS_RST
#define DBUS_PINS_SPI4_CS DBUS_PINS_SPI_CS
#define DBUS_PINS_SPI4_DC 2
#define DBUS_PINS_SPI4_COUNT 3

#define DBUS_PINS_SPI3_RST DBUS_PINS_RST
#define DBUS_PINS_SPI3_CS DBUS_PINS_SPI_CS
#define DBUS_PINS_SPI3_COUNT 2

#define DBUS_PINS_I2C_RST DBUS_PINS_RST
#define DBUS_PINS_I2C_COUNT 1

#define DBUS_PINS_MAX_COUNT 3

#define DBUS_PINS_SPI_CS_ACTIVE 0
#define DBUS_PINS_SPI_CS_INACTIVE 1
#define DBUS_PINS_SPI4_DC_CMD_MODE 0
#define DBUS_PINS_SPI4_DC_DATA_MODE 1
#define DBUS_PINS_RST_ACTIVE 0
#define DBUS_PINS_RST_INACTIVE 1


typedef struct __display_bus_custom_interface display_bus_custom_interface_t;

typedef enum {
    DBUS_MODE_CMD = 0,
    DBUS_MODE_ARGS = 1,
    DBUS_MODE_DATA = 2,
    DBUS_MODE_RAW = 3,
} dbus_mode_t;

typedef enum {
    DBUS_PIN_TYPE_RST,
    DBUS_PIN_TYPE_CS,
    DBUS_PIN_TYPE_DC
} dbus_pin_type_t;

typedef enum {
    DBUS_MODE_CHANGE_TYPE_PIN,
    DBUS_MODE_CHANGE_TYPE_BYTE,
    DBUS_MODE_CHANGE_TYPE_SEQ,
} dbus_mode_change_type_t;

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

typedef const byte_t *display_bus_seq_t;


typedef enum {
    DBUS_SEQ_NONE,
    DBUS_SEQ_INIT,
    DBUS_SEQ_RESET,
    DBUS_SEQ_SELECT,
    DBUS_SEQ_DESELECT,
    DBUS_SEQ_CMD_MODE,
    DBUS_SEQ_DATA_MODE,
    DBUS_SEQ_ARGS_MODE,
    DBUS_SEQ_SET_ADDR_WIN,
    DBUS_SEQ_CUSTOM
} dbus_seq_type_t;

// defines the D/C pin state for (C)md (A)rg (D)ata bytes of a sequence
typedef enum {
    DBUS_CAD_001 = 0b001,
    DBUS_CAD_011 = 0b011,
    DBUS_CAD_100 = 0b100,
    DBUS_CAD_110 = 0b110,
} dbus_cad_t;

typedef struct {
    dbus_mode_change_type_t mode_change_type;
    union {
        dbus_cad_t pins_cad;
        struct {
            byte_t cmd_mode_byte;
            byte_t data_mode_byte;
            nullable_uint8_t args_mode_byte;
        } bytes;
        struct {
            display_bus_seq_t cmd_mode_seq;
            display_bus_seq_t data_mode_seq;
            display_bus_seq_t args_mode_seq;
        } seq;
    };
} dbus_mode_change_t;

// TODO: instead of bus_interface, driver should have supported_interfaces
// and the selected interface lives on the display_bus
typedef struct {
    debug_name()
    display_dim_t width;
    display_dim_t height;
    display_bus_seq_t init_seq;
    display_bus_seq_t set_addr_win_seq;
    display_bus_seq_t reset_seq;
    display_bus_seq_t select_seq;
    dbus_mode_change_t mode_change;
    display_bus_seq_t deselect_seq;
    io_pin_active_mode_t cs_mode;
    io_pin_active_mode_t rst_mode;

    // display_bus_seq_t data_mode_seq;
    // display_bus_seq_t cmd_mode_seq;
    
    // io_pin_active_mode_t cmd_mode;
    

    // bool use_byte_for_mode_change;
    // byte_t cmd_mode_byte;
    // byte_t data_mode_byte;

    color_modes_t supported_color_modes;
    color_mode_t default_color_mode;
    display_bus_interfaces_t supported_interfaces;
    uint32_t max_speed_hz;
    uint8_t addr_win_bitdepth;
    // dbus_cad_t dbus_cad;
    bool use_seq_for_pin_ops;

    uint16_t rst_interval_ms;
    serial_config_t serial_config;
    // io_pin_t **pins;
} display_driver_t;

#define DISPLAY_DRIVER_DEFAULTS \
    debug_name_init("display_driver"), \
    .width = 0, \
    .height = 0, \
    .supported_interfaces = {0}, \
    .max_speed_hz = FREQ_MHZ(10), \
    .supported_color_modes = {0}, \
    .default_color_mode = COLOR_MODE_DEFAULT, \
    .init_seq = NULL, \
    .reset_seq = NULL, \
    .set_addr_win_seq = NULL, \
    .addr_win_bitdepth = 16, \
    .dbus_cad = DBUS_CAD_011, \
    .use_seq_for_pin_ops = false, \
    .rst_interval_ms = 100, \
    .serial_config = NULL, \
    .mode_change = { \
        .mode_change_type = DBUS_MODE_CHANGE_TYPE_PIN, \
        .pins = { \
            .cmd_mode = IO_PIN_ACTIVE_LOW, \
            .cs_mode = IO_PIN_ACTIVE_LOW, \
            .rst_mode = IO_PIN_ACTIVE_LOW \
        } \
    }

#define DISPLAY_DRIVER(...) ((display_driver_t){ \
    DISPLAY_DRIVER_DEFAULTS, \
    __VA_ARGS__ \
})


typedef struct {
    io_pin_t *pin;
    bool active_low;
} display_bus_pin_t;

typedef struct {
    display_driver_t *driver;
    display_bus_interface_t interface;
    display_bus_custom_interface_t *custom_interface;
    serial_config_t *serial_config;
    void *impl;
    io_pin_t *pins[DBUS_PINS_MAX_COUNT];
    component_log_t *log;
} display_bus_t;

typedef struct {
    io_pin_t *pins[DBUS_PINS_MAX_COUNT];
    display_bus_interface_t interface;
    display_bus_custom_interface_t *custom_interface;
    serial_config_t *serial_config;
    void *impl;
    log_config_t *log_config;
    component_log_t *log;
} display_bus_config_t;

#define DISPLAY_BUS_CONFIG_DEFAULTS \
    .pins = NULL, \
    .interface = DISPLAY_BUS_INTERFACE_UNKNOWN, \
    .custom_interface = NULL, \
    .serial_config = NULL, \
    .impl = NULL, \
    .log_config = NULL, \
    .log = NULL
#define DISPLAY_BUS_CONFIG(...) ((display_bus_config_t){ \
    DISPLAY_BUS_CONFIG_DEFAULTS \
    OPT_VARGS(__VA_ARGS__) \
})

typedef struct __display_bus_custom_interface {
    impl_t impl;
    code_t (*init)(display_bus_t *db, display_bus_config_t *params);
    code_t (*select)(display_bus_t *db, bool selected);
    code_t (*set_mode)(display_bus_t *db, dbus_mode_t mode);
    code_t (*data_mode)(display_bus_t *db);
    code_t (*write_bytes)(display_bus_t *db, void *data, len_t len);
    code_t (*write_raw)(display_bus_t *db, void *raw, len_t len);
    // TODO: do away with the _byte functions? they can be handled by write_bytes/write_raw
    // code_t (*write_raw_byte)(display_bus_t *db, byte_t raw);
    code_t (*write_cmd)(display_bus_t *db, void *cmd, len_t len);
    // code_t (*write_cmd_byte)(display_bus_t *db, byte_t cmd);
    code_t (*write_data)(display_bus_t *db, void *data, len_t len);
    // code_t (*write_data_byte)(display_bus_t *db, byte_t data);
    code_t (*write_args)(display_bus_t *db, void *args, len_t len);
    code_t (*write_arg)(display_bus_t *db, byte_t arg);
    code_t (*reset)(display_bus_t *db);
    code_t (*run_seq)(display_bus_t *db, display_bus_seq_t seq, byte_t *data_args);
    // TODO: implement?
    code_t (*get_dma_dst)(display_bus_t *db, dma_periph_type_t *dst_type, void **dst);
} display_bus_custom_interface_t;




code_t display_bus_init(display_bus_t *self, display_driver_t *driver, display_bus_config_t *params);
code_t display_bus_write_data(display_bus_t *self, void *data, len_t len);
code_t display_bus_reset(display_bus_t *self);
code_t display_bus_run_seq(display_bus_t *self, display_bus_seq_t seq, byte_t *data_args);

#endif