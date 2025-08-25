#include "t3/modules/examples/lvglex/module.h"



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


static spi_slave_t __spi_slave;
static spi_device_t __spi_dev;

code_t lvglex_init() {
    try_fail(display_mgr_init(&lvglex_mod.display_mgr));

    display_mgr_display_config_t config = {
        .driver_type = DISPLAY_DRIVER_ST7789v2,
        .rotation = DISPLAY_ROTATION_90,
        .resolution = {.width = 320, .height = 170},
        .bus_config = {
            .bus_type = DISPLAY_MGR_BUS_TYPE_SPI,
            .spi = {
                .spi_dev = &__spi_dev,
                .spi_slave = &__spi_slave,
                .sck = DISPLAY0_PIN_SCK,
                .mosi = DISPLAY0_PIN_MOSI,
                .cs = DISPLAY0_PIN_CS,
                .dc = DISPLAY0_PIN_DC,
                .rst = DISPLAY0_PIN_RST,
                .blk = DISPLAY0_PIN_BLK
            }
        }
    };
    
    try_fail(display_mgr_add_display(&lvglex_mod.display_mgr, &config));
    
    return CODE_SUCCESS;
}

code_t lvglex_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t lvglex_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t lvglex_enable(bool enabled) {
    // TODO: called when the system is suspending or resuming the module
    // this is a good place to enable or disable any hardware components
    // or other resources that are not needed when the module is not running
    // this is also a good place to start or stop any threads that are not needed
    // when the module is not running
    return CODE_SUCCESS;
}

code_t lvglex_update() {
    // TODO: called every frame while the module is still running
    return CODE_SUCCESS;
}

code_t lvglex_stop() {
    // TODO: called before the module is stopped, used to stop any running processes 
    // but should leave the module in a state where it can be started again
    return CODE_SUCCESS;
}

code_t lvglex_dispose() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}