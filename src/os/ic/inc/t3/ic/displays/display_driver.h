#pragma once


#include "t3/ic/displays/core.h"
#include "t3/hal/serial.h"


#if OS_CAPS(IC_DISPLAYS)

typedef enum {
    DISPLAY_DRIVER_NONE = 0,
    DISPLAY_DRIVER_SSD1306,
    DISPLAY_DRIVER_SSD1309,
    DISPLAY_DRIVER_SSD1351,
    DISPLAY_DRIVER_ST7735,
    DISPLAY_DRIVER_ST7789v2,
    DISPLAY_DRIVER_CUSTOM,
} display_driver_type_t;


typedef enum {
    DISPLAY_ADDRESSING_MODE_DEFAULT = 0,
    // In horizontal addressing mode, after the display RAM is read/written, the column address pointer is increased
    // automatically by 1. If the column address pointer reaches column end address, the column address pointer is
    // reset to column start address and page address pointer is increased by 1. The sequence of movement of the
    // page and column address point for horizontal addressing mode is shown in Figure 10-3. When both column
    // and page address pointers reach the end address, the pointers are reset to column start address and page start
    // address
    DISPLAY_ADDRESSING_MODE_HORIZONTAL = 1,
    // In vertical addressing mode, after the display RAM is read/written, the page address pointer is increased
    // automatically by 1. If the page address pointer reaches the page end address, the page address pointer is reset
    // to page start address and column address pointer is increased by 1. The sequence of movement of the page
    // and column address point for vertical addressing mode is shown in Figure 10-4. When both column and page
    // address pointers reach the end address, the pointers are reset to column start address and page start address
    DISPLAY_ADDRESSING_MODE_VERTICAL = 2,
    // In page addressing mode, after the display RAM is read/written, the column address pointer is increased
    // automatically by 1. If the column address pointer reaches column end address, the column address pointer is
    // reset to column start address and page address pointer is not changed. Users have to set the new page and
    // column addresses in order to access the next page RAM content. 
    // In normal display data RAM read or write and page addressing mode, the following steps are required to
    // define the starting RAM access pointer location:
    // • Set the page start address of the target display location by command B0h to B7h.
    // • Set the lower start column address of pointer by command 00h~0Fh.
    // • Set the upper start column address of pointer by command 10h~1Fh.
    // For example, if the page address is set to B2h, lower column address is 03h and upper column address is 10h,
    // then that means the starting column is SEG3 of PAGE2. 
    DISPLAY_ADDRESSING_MODE_PAGE = 4,
    DISPLAY_ADDRESSING_MODE_ALL = DISPLAY_ADDRESSING_MODE_HORIZONTAL | DISPLAY_ADDRESSING_MODE_VERTICAL | DISPLAY_ADDRESSING_MODE_PAGE,
} display_addressing_mode_t;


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
    // optional: the controller's display inversion on/off commands. used by
    // display_set_inversion(), see display_inversion_t in display.h.
    display_bus_seq_t invert_on_seq;
    display_bus_seq_t invert_off_seq;
    io_pin_active_mode_t cs_mode;
    io_pin_active_mode_t rst_mode;
    color_modes_t supported_color_modes;
    color_mode_t default_color_mode;
    display_addressing_mode_t supported_addressing_modes;
    display_addressing_mode_t default_addressing_mode;
    display_bus_interfaces_t supported_interfaces;
    uint32_t max_speed_hz;
    uint8_t addr_win_bitdepth;
    bool use_seq_for_pin_ops;
    uint16_t rst_interval_ms;
    serial_config_t serial_config;
    byte_t *(*alloc_px_buf)(display_t *display, size_t buf_size);
    len_t (*calc_px_buf_size)(display_t *display, size2_t area);
    byte_t *(*init_px_buf)(display_t *display, byte_t *buf, len_t buf_size);
    byte_t (*get_i2c_ctrl_byte)(display_t *display, bool is_data);
    code_t (*get_init_args)(display_t *display, byte_t init_args_data[DISPLAY_INIT_ARGS_LEN]);
} display_driver_t;

#define DISPLAY_DRIVER_DEFAULTS \
    debug_name_init("display_driver"), \
    .width = 0, \
    .height = 0, \
    .supported_interfaces = {0}, \
    .max_speed_hz = FREQ_MHZ(10), \
    .supported_color_modes = {0}, \
    .default_color_mode = COLOR_MODE_DEFAULT, \
    .supported_addressing_modes = DISPLAY_ADDRESSING_MODE_DEFAULT, \
    .default_addressing_mode = DISPLAY_ADDRESSING_MODE_DEFAULT, \
    .init_seq = NULL, \
    .reset_seq = NULL, \
    .set_addr_win_seq = NULL, \
    .invert_on_seq = NULL, \
    .invert_off_seq = NULL, \
    .addr_win_bitdepth = 16, \
    .dbus_cad = DBUS_CAD_011, \
    .use_seq_for_pin_ops = false, \
    .rst_interval_ms = 100, \
    .serial_config = NULL, \
    .get_init_args = NULL, \
    .mode_change = { \
        .mode_change_type = DBUS_MODE_CHANGE_TYPE_PIN, \
        .pins = { \
            .cmd_mode = IO_PIN_ACTIVE_LOW, \
            .cs_mode = IO_PIN_ACTIVE_LOW, \
            .rst_mode = IO_PIN_ACTIVE_LOW \
        } \
    }
#define DISPLAY_DRIVER_CONFIG(...) CONFIG(display_driver_t, DISPLAY_DRIVER_DEFAULTS OPT_VARGS(__VA_ARGS__))

#endif