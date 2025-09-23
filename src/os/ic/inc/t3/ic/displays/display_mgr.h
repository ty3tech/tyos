#pragma once


#include "t3/ic/displays/display.h"
#include "t3/ic/displays/display_driver.h"
#include "t3/gui/canvas.h"
#include "t3/containers/arraylist.h"


#if OS_CAPS(IC_DISPLAY_MGR)

// BACKLIGHT
#define DISPLAY0_PIN_BLK 15
// RESET
#define DISPLAY0_PIN_RST 14
// SPI
#define DISPLAY0_SPI_INST 1
#define DISPLAY0_PIN_CS 13
#define DISPLAY0_PIN_SCK 10
#define DISPLAY0_PIN_MOSI 11
#define DISPLAY0_PIN_DC 12
// I2C
#define DISPLAY0_I2C_INST 0
#define DISPLAY0_PIN_SDA 4
#define DISPLAY0_PIN_SCL 5


// BACKLIGHT
#define DISPLAY1_PIN_BLK 15
// RESET
#define DISPLAY1_PIN_RST 9
// SPI
#define DISPLAY1_SPI_INST 0
#define DISPLAY1_PIN_CS 13
#define DISPLAY1_PIN_SCK 14
#define DISPLAY1_PIN_MOSI 15
#define DISPLAY1_PIN_DC 22
// I2C
#define DISPLAY1_I2C_INST 1
#define DISPLAY1_PIN_SDA 2
#define DISPLAY1_PIN_SCL 3


typedef enum {
    DISPLAY_MGR_BUS_TYPE_NONE = 0,
    DISPLAY_MGR_BUS_TYPE_SPI,
    DISPLAY_MGR_BUS_TYPE_I2C,
#if HAL_CAPS(PIO)
    DISPLAY_MGR_BUS_TYPE_PIO,
#endif
    DISPLAY_MGR_BUS_TYPE_CUSTOM,
} display_mgr_bus_type_t;

typedef struct {
    inst_num_t inst_num;
    inst_num_t sck;
    inst_num_t mosi;
    inst_num_t miso;
    inst_num_t cs;
    inst_num_t dc;
    inst_num_t rst;
    inst_num_t blk;
    spi_slave_t *spi_slave;
    spi_device_t *spi_dev;
} display_mgr_spi_config_t;
#define DISPLAY_MGR_SPI_CONFIG_DEFAULT \
    .inst_num = INST_NUM_INVALID, \
    .sck = INST_NUM_INVALID, \
    .mosi = INST_NUM_INVALID, \
    .miso = INST_NUM_INVALID, \
    .cs = INST_NUM_INVALID, \
    .dc = INST_NUM_INVALID, \
    .rst = INST_NUM_INVALID, \
    .blk = INST_NUM_INVALID, \
    .spi_slave = NULL, \
    .spi_dev = NULL
#define DISPLAY_MGR_SPI_CONFIG(...) CONFIG(display_mgr_spi_config_t, DISPLAY_MGR_SPI_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct {
    inst_num_t inst_num;
    inst_num_t scl;
    inst_num_t sda;
    inst_num_t dc;
    inst_num_t rst;
    inst_num_t blk;
    flags8_t flags;
    i2c_addr_t addr;
    i2c_dev_t *i2c_dev;
} display_mgr_i2c_config_t;
#define DISPLAY_MGR_I2C_CONFIG_DEFAULT \
    .inst_num = INST_NUM_INVALID, \
    .scl = INST_NUM_INVALID, \
    .sda = INST_NUM_INVALID, \
    .dc = INST_NUM_INVALID, \
    .rst = INST_NUM_INVALID, \
    .blk = INST_NUM_INVALID, \
    .flags = I2C_FLAG_NONE, \
    .addr = 0x3CU, \
    .i2c_dev = NULL
#define DISPLAY_MGR_I2C_CONFIG(...) CONFIG(display_mgr_i2c_config_t, DISPLAY_MGR_I2C_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

#if HAL_CAPS(PIO)
typedef struct {
    display_bus_custom_interface_t *custom_display_interface;
    rp2_pio_display_bus_interface_spi4_t *pio_display_interface;
} display_mgr_pio_config_t;
#endif
#define DISPLAY_MGR_PIO_CONFIG_DEFAULT \
    .custom_display_interface = NULL, \
    .pio_display_interface = NULL
#define DISPLAY_MGR_PIO_CONFIG(...) CONFIG(display_mgr_pio_config_t, DISPLAY_MGR_PIO_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct {
    display_mgr_bus_type_t bus_type;
    // display_bus_config_t bus_params;
    pin_num_scheme_t pin_num_scheme;
    union {
        display_mgr_spi_config_t spi;
        display_mgr_i2c_config_t i2c;
#if HAL_CAPS(PIO)
        display_mgr_pio_config_t pio;
#endif
    };
} display_mgr_bus_config_t;

#if HAL_CAPS(PIO)
#define DISPLAY_MGR_BUS_PIO_CONFIG_DEFAULT \
    .pio = DISPLAY_MGR_PIO_CONFIG(), 
#else
#define DISPLAY_MGR_BUS_PIO_CONFIG_DEFAULT 
#endif

#define DISPLAY_MGR_BUS_CONFIG_DEFAULT \
    .bus_type = DISPLAY_MGR_BUS_TYPE_NONE, \
    .pin_num_scheme = PIN_NUM_SCHEME_GPIO, \
    DISPLAY_MGR_BUS_PIO_CONFIG_DEFAULT \
    .i2c = DISPLAY_MGR_I2C_CONFIG(), \
    .spi = DISPLAY_MGR_SPI_CONFIG()
#define DISPLAY_MGR_BUS_CONFIG(...) CONFIG(display_mgr_bus_config_t, DISPLAY_MGR_BUS_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct {
    display_driver_type_t driver_type;
    drawing_surface_rotation_t rotation;
    size2_t *resolution;
    color_mode_t color_mode;
    display_mgr_bus_config_t bus_config;
    display_config_t display_config;
    display_t *display;
    impl_t *display_impl;
    frame_buf_init_args_t frame_buf;
} display_mgr_display_config_t;
#define DISPLAY_MGR_DISPLAY_CONFIG_DEFAULT \
    .driver_type = DISPLAY_DRIVER_NONE, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .resolution = NULL, \
    .color_mode = COLOR_MODE_DEFAULT, \
    .bus_config = DISPLAY_MGR_BUS_CONFIG(), \
    .display_config = DISPLAY_CONFIG(), \
    .frame_buf = FRAME_BUF_INIT_ARGS_NONE, \
    .display = NULL, \
    .display_impl = NULL
#define DISPLAY_MGR_DISPLAY_CONFIG(...) CONFIG(display_mgr_display_config_t, DISPLAY_MGR_DISPLAY_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct {
    display_t *display;
    impl_t *display_impl;
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    frame_buf_t *frame_buf;
#endif
} managed_display_t;

typedef struct {
    arraylist_t displays;
    managed_display_t *default_display;
} display_mgr_t;


code_t display_mgr_init(display_mgr_t *self);
code_t display_mgr_add_display(display_mgr_t *self, display_mgr_display_config_t *config);
code_t display_mgr_get_display(display_mgr_t *self, sindex_t index, display_t **out_display);
sindex_t display_mgr_get_display_index(display_mgr_t *self, display_t *display);
managed_display_t *display_mgr_get_default(display_mgr_t *self);
code_t display_mgr_set_default(display_mgr_t *self, display_t *display);

drawing_surface_t *managed_display_get_surface(managed_display_t *md);

#if OS_CAPS(IC_DISPLAYS_SSD1306)
code_t display_mgr_add_ssd1306_i2c(display_mgr_t *self, display_mgr_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_SSD1309)
code_t display_mgr_add_ssd1309_spi(display_mgr_t *self, display_mgr_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_SSD1351)
code_t display_mgr_add_ssd1351_spi(display_mgr_t *self, display_mgr_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_ST7735)
code_t display_mgr_add_st7735_spi(display_mgr_t *self, display_mgr_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_ST7789v2)
code_t display_mgr_add_st7789v2_spi(display_mgr_t *self, display_mgr_display_config_t *config);
#endif

#endif