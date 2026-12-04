#pragma once


#include "t3/ic/displays/core.h"
#include "t3/ic/displays/display_driver.h"
#include "t3/core/time.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"
#include "t3/hal/dma.h"


#if OS_CAPS(IC_DISPLAYS)


#define CFG_IC_DISPLAYS_LOG_DBUS_DATA 1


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
#define DBUS_CAAAAA(cmd, a0, a1, a2, a3, a4) (DBUS_OP_CMD), (cmd), (DBUS_OP_ARG), (a0), (DBUS_OP_ARG), (a1), (DBUS_OP_ARG), (a2), (DBUS_OP_ARG), (a3), (DBUS_OP_ARG), (a4)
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
// run a predefined sequence of bus operations. must be of type: dbus_seq_type_t
#define DBUS_SEQ(seq_type) (DBUS_OP_RUN_SEQ), (seq_type)

// potentially common to all interfaces
#define DBUS_PINS_RST 0

// common to all SPI interfaces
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

// ensure default active/inactive and command/data mode macros are defined if not user-defined
#ifndef DBUS_PINS_SPI_CS_ACTIVE
#ifdef DBUS_PINS_SPI_CS_INACTIVE
#define DBUS_PINS_SPI_CS_ACTIVE (!DBUS_PINS_SPI_CS_INACTIVE)
#else
#define DBUS_PINS_SPI_CS_ACTIVE 0
#endif
#endif
#ifndef DBUS_PINS_SPI_CS_INACTIVE
#define DBUS_PINS_SPI_CS_INACTIVE (!DBUS_PINS_SPI_CS_ACTIVE)
#endif

#ifndef DBUS_PINS_SPI3_DC_CMD_MODE
#ifdef DBUS_PINS_SPI3_DC_DATA_MODE
#define DBUS_PINS_SPI3_DC_CMD_MODE (!DBUS_PINS_SPI3_DC_DATA_MODE)
#else
#define DBUS_PINS_SPI3_DC_CMD_MODE 0
#endif
#endif
#ifndef DBUS_PINS_SPI3_DC_DATA_MODE
#define DBUS_PINS_SPI3_DC_DATA_MODE (!DBUS_PINS_SPI3_DC_CMD_MODE)
#endif

#ifndef DBUS_PINS_RST_ACTIVE
#ifdef DBUS_PINS_RST_INACTIVE
#define DBUS_PINS_RST_ACTIVE (!DBUS_PINS_RST_INACTIVE)
#else
#define DBUS_PINS_RST_ACTIVE 0
#endif
#endif
#ifndef DBUS_PINS_RST_INACTIVE
#define DBUS_PINS_RST_INACTIVE (!DBUS_PINS_RST_ACTIVE)
#endif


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
    // serial clock in Hz for this display's wiring. 0 keeps what the driver (or
    // serial_config) set, which is normally the controller's maximum. never raised above
    // the driver's max_speed_hz. lower it for long or noisy wiring.
    uint32_t baudrate;
    void *impl;
    log_config_t *log_config;
    component_log_t *log;
} display_bus_config_t;



#define DISPLAY_BUS_CONFIG_DEFAULTS \
    .pins = NULL, \
    .interface = DISPLAY_BUS_INTERFACE_UNKNOWN, \
    .custom_interface = NULL, \
    .serial_config = NULL, \
    .baudrate = 0, \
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
code_t display_bus_set_mode(display_bus_t *self, dbus_mode_t mode);
code_t display_bus_write_data(display_bus_t *self, void *data, len_t len);
code_t display_bus_reset(display_bus_t *self);
// true when the bus can tell whether the display is there (display_bus_probe). I2C
// can, because a device acknowledges its address. SPI and parallel displays only
// listen, so there is nothing to ask.
bool display_bus_can_probe(display_bus_t *self);
// asks the display whether it is there, without sending it anything. CODE_SUCCESS if
// it answers, CODE_NOT_CONNECTED if not, CODE_UNSUPPORTED on a bus that can't tell.
code_t display_bus_probe(display_bus_t *self);
code_t display_bus_run_seq(display_bus_t *self, display_bus_seq_t seq, byte_t *data_args);

#endif