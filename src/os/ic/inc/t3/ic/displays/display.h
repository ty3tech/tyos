// goldmine of c display drivers
// https://github.com/olikraus/u8g2/tree/master/csrc

// https://github.com/olikraus/Ucglib_Arduino/tree/master

#pragma once


#include "t3/ic/displays/core.h"
#include "t3/ic/displays/display_driver.h"
#include "t3/core/stream.h"
#include "t3/core/time.h"
#include "t3/ic/displays/display_bus.h"
#include "t3/ic/displays/frame_buf.h"
#include "t3/io/pins.h"
#include "t3/io/pwm.h"


#if OS_CAPS(IC_DISPLAYS)

// the backlight can be dimmed with a PWM output when the port and build have one
#define DISPLAY_BACKLIGHT_PWM (HAL_CAPS(PWM_OUT) && OS_CAPS(IO_PWM_OUT))
// PWM frequency for the backlight when display_backlight_config_t doesn't set one
#ifndef CFG_IC_DISPLAYS_BACKLIGHT_PWM_HZ
#define CFG_IC_DISPLAYS_BACKLIGHT_PWM_HZ 100000
#endif

#define CFG_IC_DISPLAYS_PX_BUF_MAX_STACK_SIZE 1024
#define CFG_IC_DISPLAYS_PX_BUF_ALWAYS_ALLOC 0 // if set to 1, will always use heap allocation for pixel buffers instead of stack allocation

typedef struct __display display_t;
typedef bool (*display_caps_t)(struct __display *display);

extern const display_caps_t display_caps_true;
extern const display_caps_t display_caps_false;



// typedef struct {
//     // mirror y-axis memory. 0=NORMAL | 1=MIRROR
//     bool my;
//     // mirror x-axis memory. 0=NORMAL | 1=MIRROR
//     bool mx;
//     // exchange x/y axis memory, orientation flip. 0=NORMAL | 1=FLIP
//     bool mv;
//     // line/x-axis scan order. 0=top to bottom | 1=bottom to top
//     bool ml;
//     // rgb/bgr bit order. 0=RGB | 1=BGR
//     bool rgb;
//     // col/y-axis scan order. 0=left to right | 1=right to left
//     bool mh;
// } display_madctl_t;


// TODO: do we need to store the column and row start separately from the x and y start?
// then don't appear to be used anywhere in the current implementation
typedef struct {
    pt1_t colstart;
    pt1_t rowstart;
    pt1_t xstart;
    pt1_t ystart;
} display_window_t;

// Display inversion: the controller command that inverts every pixel (INVON/INVOFF on the
// ST77xx family, A7h/A6h on the SSD13xx family). Whether a panel needs it is a property
// of the glass, not of the controller: IPS panels on an ST7789 want it on to show true
// colours, TN panels on the same controller want it off. So it is set per display.
typedef enum {
    // send nothing: the panel keeps whatever the driver's init sequence leaves
    DISPLAY_INVERSION_DEFAULT = 0,
    DISPLAY_INVERSION_OFF,
    DISPLAY_INVERSION_ON,
} display_inversion_t;

// How a panel's backlight is wired. Like inversion this belongs to the module and not to
// the controller, so it is part of display_config_t and handled in display.c for every
// driver.
typedef struct {
    // NULL when the module has no backlight pin, or it isn't connected to the MCU
    io_pin_t *pin;
    // the pin level that turns the light on. most modules are active high, some are not
    // (and not always as their datasheet says).
    io_pin_active_mode_t active_mode;
    // brightness to set once the display has been initialised: 0.0 (off) to 1.0 (full).
    // the light is held off until then.
    float level;
    // drive the pin from a PWM output, so that levels between off and full work. without
    // it, or when no PWM output is free, any level above 0 is full on.
    bool use_pwm;
    // 0 uses CFG_IC_DISPLAYS_BACKLIGHT_PWM_HZ
    uint32_t pwm_frequency;
} display_backlight_config_t;
#define DISPLAY_BACKLIGHT_CONFIG_DEFAULTS \
    .pin = NULL, \
    .active_mode = IO_PIN_ACTIVE_HIGH, \
    .level = 1.0f, \
    .use_pwm = true, \
    .pwm_frequency = 0

typedef struct {
    io_pin_t *pin;
    io_pin_active_mode_t active_mode;
    // the level last set with display_set_backlight
    float level;
#if DISPLAY_BACKLIGHT_PWM
    // NULL when the pin is driven as a plain GPIO
    pwmout_t *pwm;
#endif
} display_backlight_t;

typedef struct __display_state display_state_t;

typedef struct __display {
    display_driver_t *driver;
    display_bus_t bus;
    drawing_surface_t surface;
    // the native width of the display, before any transformations
    display_dim_t width;
    // the native height of the display, before any transformations
    display_dim_t height;
    // drawing_surface_rotation_t rotation;
    display_window_t win;
    display_addressing_mode_t addressing_mode;
    display_inversion_t inversion;
    display_backlight_t backlight;
    // the display stopped answering and has not been set up again yet. only ever set on
    // a bus that can tell (display_bus_can_probe). see display_is_connected.
    bool is_lost;
    // when a lost display was last looked for (ticks)
    ticks_t lost_probe_at;
    code_t (*set_addr_win)(display_t *display, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h);
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    size_t (*calc_frame_buf_size)(display_t *display);
    memblock_t (*alloc_frame_buf_bytes)(display_t *display);
    frame_buf_t *(*create_frame_buf)(display_t *display, frame_buf_config_t *config);
    code_t (*init_frame_buf)(display_t *display, frame_buf_t *frame_buf, frame_buf_config_t *config);
#endif
    code_t (*reset)(display_t *self);
    // TODO: start storing caps fields like these in a sub-structure for organization?
    // struct {
    //     display_caps_t can_scroll;
    //     display_caps_t can_rotate;
    //     display_caps_t can_set_backlight;
    // } caps;
    display_caps_t can_scroll;
    display_caps_t can_rotate;
    display_caps_t can_set_backlight;
    code_t (*set_rotation)(display_t *display, drawing_surface_rotation_t rot);
    code_t (*set_backlight)(display_t *display, float brightness);
    code_t (*set_color_mode)(display_t *display, color_mode_t color_mode);
    code_t (*get_serial_config)(display_t *display, serial_config_t *out_config);
    impl_t impl;
    display_state_t *state;
} display_t;

typedef struct {
    impl_t display_impl;
    drawing_surface_rotation_t rotation;
    size2_t *resolution;
    display_window_t *win;
    color_mode_t color_mode;
    display_addressing_mode_t addressing_mode;
    // applied after the init sequence, and again after every display_reinit
    display_inversion_t inversion;
    // backlight pin, polarity and starting level. see display_backlight_config_t
    display_backlight_config_t backlight;
    code_t (*set_rotation)(display_t *display, drawing_surface_rotation_t rot);
    // only for displays that set brightness some other way than a backlight pin (for
    // example a contrast command). when NULL and backlight.pin is set, display.c
    // handles it.
    code_t (*set_backlight)(display_t *display, float brightness);
    code_t (*set_color_mode)(display_t *display, color_mode_t color_mode);
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    size_t (*calc_frame_buf_size)(display_t *display);
    memblock_t (*alloc_frame_buf_bytes)(display_t *display);
    frame_buf_t *(*create_frame_buf)(display_t *display, frame_buf_config_t *config);
    code_t (*init_frame_buf)(display_t *display, frame_buf_t *frame_buf, frame_buf_config_t *config);
#endif
    code_t (*dispose)(display_t *display);
    code_t (*get_init_args)(display_t *display, byte_t init_args_data[DISPLAY_INIT_ARGS_LEN]);
    code_t (*get_serial_config)(display_t *display, serial_config_t *out_config);
    display_bus_config_t bus_params;
} display_config_t;
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
#define DISPLAY_FRAME_BUF_CONFIG_DEFAULTS \
    .init_frame_buf = NULL, \
    .calc_frame_buf_size = NULL, \
    .alloc_frame_buf_bytes = NULL, \
    .create_frame_buf = NULL, \
    .init_frame_buf = NULL
#else
#define DISPLAY_FRAME_BUF_CONFIG_DEFAULTS
#endif
#define DISPLAY_CONFIG_DEFAULTS \
    .display_impl = NULL, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .addressing_mode = DISPLAY_ADDRESSING_MODE_DEFAULT, \
    .resolution = NULL, \
    .win = NULL, \
    .color_mode = COLOR_MODE_DEFAULT, \
    .inversion = DISPLAY_INVERSION_DEFAULT, \
    .backlight = { DISPLAY_BACKLIGHT_CONFIG_DEFAULTS }, \
    .set_rotation = NULL, \
    .set_backlight = NULL, \
    .init_frame_buf = NULL, \
    .set_color_mode = NULL, \
    DISPLAY_FRAME_BUF_CONFIG_DEFAULTS, \
    .dispose = NULL, \
    .get_init_args = NULL, \
    .get_serial_config = NULL, \
    .bus_params = { \
        .interface = DISPLAY_BUS_INTERFACE_UNKNOWN, \
        .impl = NULL, \
        .pins = NULL, \
    }
#define DISPLAY_CONFIG(...) CONFIG(display_config_t, DISPLAY_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))


#if OS_CAPS(IO_I2C)
code_t display_init_i2c(display_t *self, display_driver_t *driver, 
    i2c_slave_t *i2c_slave, io_pin_t *rst, display_config_t *params);
#endif

#if OS_CAPS(IO_SPI)
code_t display_init_spi4(display_t *self, display_driver_t *driver, 
    spi_slave_t *spi_slave, io_pin_t *dc, io_pin_t *rst, display_config_t *params);
#endif

code_t display_init(display_t *self, display_driver_t *driver, display_config_t *params);
color_mode_t display_get_color_mode(display_t *self);
code_t display_set_color_mode(display_t *self, color_mode_t color_mode);
// brightness is 0.0 (off) to 1.0 (full). fails when the display has no backlight control.
code_t display_set_backlight(display_t *self, float brightness);
// turns the controller's inversion on or off. DISPLAY_INVERSION_DEFAULT sends nothing and
// stops the setting being re-applied on a reinit. fails when the driver has no
// invert_on_seq/invert_off_seq.
code_t display_set_inversion(display_t *self, display_inversion_t inversion);
code_t display_set_addr_win(display_t *self, display_dim_t x0, display_dim_t y0, display_dim_t w, display_dim_t h);
code_t display_draw_px(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color);
code_t display_draw_px_alpha(drawing_surface_t *surface, pt1_t x, pt1_t y, color_t color, uint8_t alpha);
code_t display_fill_rect(drawing_surface_t *surface, pt1_t x, pt1_t y, dim_t w, dim_t h, color_t color);
code_t display_draw(display_t *self, rect2_t *area, byte_t *px_map);
drawing_surface_t *display_get_surface(display_t *self);
display_orientation_t display_get_native_orientation(display_t *display);
display_orientation_t display_get_orientation(display_t *display);
size2_t display_get_resolution(display_t *display);
pt2_t display_get_win_offset(display_t *self);
bounds2_t display_get_bounds(display_t *display);
drawing_surface_rotation_t display_get_rotation(display_t *display);
code_t display_set_rotation(display_t *display, drawing_surface_rotation_t rotation);
display_addressing_mode_t display_get_addressing_mode(display_t *self);
code_t display_reset(display_t *display, bool hard_reset);
code_t display_reinit(display_t *self, byte_t *init_args);

// ---- a display that is unplugged while running ----
//
// On a bus where the display acknowledges what it is sent (I2C), a display that stops
// answering is noticed when the next address window is set. From then on nothing is
// sent to it: setting the window returns CODE_NOT_CONNECTED, without logging, and every
// DISPLAY_RECOVER_INTERVAL_MS the display is looked for again. When it answers it is
// set up from scratch (display_recover) and drawing carries on, so a caller only has
// to keep sending frames and treat CODE_NOT_CONNECTED as "not now".
//
// SPI and parallel displays never answer, so none of this applies to them: writes to a
// display that isn't there succeed, and it has to be set up again by hand
// (display_recover) when it is back.
#ifndef DISPLAY_RECOVER_INTERVAL_MS
#define DISPLAY_RECOVER_INTERVAL_MS 250
#endif
// false while a display is known to be gone. always true on a bus that can't tell.
bool display_is_connected(display_t *self);
// sets the controller up again as display_init did: reset, init sequence, inversion,
// colour mode, rotation, backlight level. for a display that lost power. what was on
// the screen is gone: send a frame afterwards.
code_t display_recover(display_t *self);
void display_dispose(display_t *self);

#endif