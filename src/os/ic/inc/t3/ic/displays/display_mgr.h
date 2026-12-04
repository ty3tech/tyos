#pragma once


#include "t3/ic/displays/display.h"
#include "t3/ic/displays/display_driver.h"
#include "t3/gui/canvas.h"
#include "t3/containers/arraylist.h"


#if OS_CAPS(IC_DISPLAY_MGR)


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
    spi_bus_t *bus;
    inst_num_t sck;
    inst_num_t mosi;
    inst_num_t miso;
    inst_num_t cs;
    inst_num_t dc;
    inst_num_t rst;
    inst_num_t blk;
    io_pin_active_mode_t cs_active_mode;
    spi_master_t *master;
    spi_slave_t *slave;
    spi_device_t *slave_device;
} display_mgr_spi_config_t;
#define DISPLAY_MGR_SPI_CONFIG_DEFAULT \
    .inst_num = INST_NUM_INVALID, \
    .bus = NULL, \
    .sck = INST_NUM_INVALID, \
    .mosi = INST_NUM_INVALID, \
    .miso = INST_NUM_INVALID, \
    .cs = INST_NUM_INVALID, \
    .dc = INST_NUM_INVALID, \
    .rst = INST_NUM_INVALID, \
    .blk = INST_NUM_INVALID, \
    .cs_active_mode = IO_PIN_ACTIVE_LOW, \
    .master = NULL, \
    .slave_device = NULL, \
    .slave = NULL
#define DISPLAY_MGR_SPI_CONFIG(...) CONFIG(display_mgr_spi_config_t, DISPLAY_MGR_SPI_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

// the I2C counterpart of display_mgr_spi_config_t.
//  - bus: the bus to use. NULL = the board's instance inst_num.
//  - scl, sda: pin numbers. INST_NUM_INVALID = the pins the bus already has, or the
//    port's default pins for the instance.
//  - rst: the display's reset pin, for modules that bring it out. INST_NUM_INVALID = none.
//  - master: storage for the bus's master. NULL = the master the bus already has (an
//    I2C bus is often shared with other devices), or a newly allocated one.
//  - slave, slave_device: storage for the display as a device on the bus. NULL = allocated.
// the manager writes the bus, master, slave and device it ended up using back into the config.
typedef struct {
    inst_num_t inst_num;
    i2c_bus_t *bus;
    inst_num_t scl;
    inst_num_t sda;
    inst_num_t rst;
    inst_num_t blk;
    i2c_slave_flag_t flags;
    i2c_addr_t addr;
    i2c_master_t *master;
    i2c_slave_t *slave;
    i2c_device_t *slave_device;
} display_mgr_i2c_config_t;
#define DISPLAY_MGR_I2C_CONFIG_DEFAULT \
    .inst_num = INST_NUM_INVALID, \
    .bus = NULL, \
    .scl = INST_NUM_INVALID, \
    .sda = INST_NUM_INVALID, \
    .rst = INST_NUM_INVALID, \
    .blk = INST_NUM_INVALID, \
    .flags = I2C_SLAVE_FLAG_NONE, \
    .addr = 0x3CU, \
    .master = NULL, \
    .slave = NULL, \
    .slave_device = NULL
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

// spi, i2c and pio share their storage (a union), so only the one that bus_type names
// holds anything meaningful. DISPLAY_MGR_BUS_CONFIG() leaves the SPI defaults in it.
// for another bus type, assign that member as a whole so that every field of it gets
// its default:
//     cfg.bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_I2C;
//     cfg.bus_config.i2c = DISPLAY_MGR_I2C_CONFIG(.inst_num = 0, .addr = 0x3c);
// setting single i2c fields on top of the SPI defaults leaves the rest holding
// whatever the SPI defaults put in those bytes.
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

// TODO: rename to managed_display_config_t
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
} managed_display_config_t;
#define MANAGED_DISPLAY_CONFIG_DEFAULT \
    .driver_type = DISPLAY_DRIVER_NONE, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .resolution = NULL, \
    .color_mode = COLOR_MODE_DEFAULT, \
    .bus_config = DISPLAY_MGR_BUS_CONFIG(), \
    .display_config = DISPLAY_CONFIG(), \
    .frame_buf = FRAME_BUF_INIT_ARGS_NONE, \
    .display = NULL, \
    .display_impl = NULL
#define MANAGED_DISPLAY_CONFIG(...) CONFIG(managed_display_config_t, MANAGED_DISPLAY_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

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
code_t display_mgr_add_display(display_mgr_t *self, managed_display_config_t *config);
code_t display_mgr_get_display(display_mgr_t *self, sindex_t index, managed_display_t **out_display);
sindex_t display_mgr_get_display_index(display_mgr_t *self, display_t *display);
managed_display_t *display_mgr_get_default(display_mgr_t *self);
code_t display_mgr_set_default(display_mgr_t *self, display_t *display);

drawing_surface_t *managed_display_get_surface(managed_display_t *md);

#if OS_CAPS(IC_DISPLAYS_SSD1306)
code_t display_mgr_add_ssd1306_i2c(display_mgr_t *self, managed_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_SSD1309)
code_t display_mgr_add_ssd1309_spi(display_mgr_t *self, managed_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_SSD1351)
code_t display_mgr_add_ssd1351_spi(display_mgr_t *self, managed_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_ST7735)
code_t display_mgr_add_st7735_spi(display_mgr_t *self, managed_display_config_t *config);
#endif
#if OS_CAPS(IC_DISPLAYS_ST7789v2)
code_t display_mgr_add_st7789v2_spi(display_mgr_t *self, managed_display_config_t *config);
#endif

#endif