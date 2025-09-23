#pragma once


#include "t3/ic/displays/core.h"
#include "t3/hal/serial.h"


typedef enum {
    DISPLAY_DRIVER_NONE = 0,
    DISPLAY_DRIVER_SSD1306,
    DISPLAY_DRIVER_SSD1309,
    DISPLAY_DRIVER_SSD1351,
    DISPLAY_DRIVER_ST7735,
    DISPLAY_DRIVER_ST7789v2,
    DISPLAY_DRIVER_CUSTOM,
} display_driver_type_t;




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
    color_modes_t supported_color_modes;
    color_mode_t default_color_mode;
    display_bus_interfaces_t supported_interfaces;
    uint32_t max_speed_hz;
    uint8_t addr_win_bitdepth;
    bool use_seq_for_pin_ops;
    uint16_t rst_interval_ms;
    serial_config_t serial_config;
    byte_t *(*alloc_px_buf)(display_t *display, size_t buf_size);
    len_t (*calc_px_buf_size)(display_t *display, size2_t area);
    byte_t *(*init_px_buf)(display_t *display, byte_t *buf, len_t buf_size);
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

