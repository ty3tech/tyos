#include "t3/ic/displays/ssd1351.h"


#if OS_CAPS(IC_DISPLAYS_SSD1351)

// static const byte_t __ssd1351_std_init_seq[] = {
//     DBUS_BEGIN_SEQ(),

//     DBUS_CAA(0xfd, 0x12, 0xb1), // unlock driver
//     // DBUS_CA(0xfd, 0xb1), // unlock driver
//     DBUS_C(0xa4), // display off
//     DBUS_C(0xae), // sleep mode on

//     DBUS_C(0xa4), // display off
//     DBUS_C(0xae),  // sleep mode on

//     DBUS_CAA(0x15, 0x00, 0x7f),  // set column address

//     DBUS_CAA(0x75, 0x00, 0x7f),  // set row address

//     DBUS_CAAA(0xb2, 0xa4, 0x00, 0x00),  // display enhancement

//     DBUS_CA(0xb3, 0xF0),  // set dclk

//     DBUS_CA(0xca, 0x7f),  // set multiplex ratio

//     DBUS_CA(0xa0, 0x51),  // segment remap

//     DBUS_CA(0xa1, 0x40),  // start line

//     DBUS_CA(0xa2, 0x40),  // display offset

//     // DBUS_C(0xb5);  // set gpio
//     // DBUS_C(0x00);  // GPIO0/1 input disabled

//     DBUS_CA(0xab, 0x01),  // function select

//     DBUS_CA(0xb1, 0x32),  // set phase length / precharge

//     DBUS_CA(0xbb, 0x1f),  // set precharge level

//     DBUS_CA(0xbe, 0x05),  // vcomm-h level

//     DBUS_C(0xa6),    // display on - normal

//     DBUS_CAAA(0xc1, 0x8a, 0x51, 0x8a),  // set color contrast control

//     DBUS_CA(0xc7, 0x0f),  // set master contrast control

//     DBUS_CAAA(0xb4, 0xa0, 0xb5, 0x55),  // set VSL segment low voltage

//     DBUS_CA(0xb6, 0x01),  // set precharge 2

//     // DBUS_C(0xa5); // display on - GS63
//     // DBUS_C(0xa6);    // display on - normal
//     // DBUS_C(0xa7);    // display on - inverse

//     DBUS_DLY(200),

//     DBUS_C(0xaf), // sleep mode off

//     DBUS_END_SEQ()
// };

// static const byte_t __ssd1351_rst_seq[] = {
//     DBUS_BEGIN_SEQ(),

//     // TODO: determine what delay is actually necessary here, 1.5s has to be too much
//     // but 100-200ms was not enough
//     DBUS_PIN_HIGH(0), // rst high
//     DBUS_DLY(500),
//     DBUS_PIN_LOW(0), // rst low
//     DBUS_DLY(500),
//     DBUS_PIN_HIGH(0), // rst high
//     DBUS_DLY(500),

//     DBUS_END_SEQ()
// };

// static const byte_t __ssd1351_set_addr_win_seq[] = {
//     DBUS_C(0x15),
//     DBUS_OP_DATA_ARG,
//     DBUS_OP_DATA_ARG,
//     DBUS_C(0x75),
//     DBUS_C(0x5c),
// };

// display_driver_t display_driver_ssd1309 = {
//     .width = SSD1351_DRIVER_WIDTH,
//     .height = SSD1351_DRIVER_HEIGHT,
//     .bus_interface = DISPLAY_BUS_INTERFACE_SPI4,
//     .bus_impl = NULL,
//     .max_speed_hz = MHZ(1),
//     .supported_color_modes = {
//         .len = 1,
//         .modes = (color_mode_t[]){
//             COLOR_MODE_RGB444,
//             COLOR_MODE_RGB565,
//             COLOR_MODE_RGB666
//         }
//     },
//     .default_color_mode = COLOR_MODE_RGB565,
//     .init_seq = __ssd1351_std_init_seq,
//     .reset_seq = __ssd1351_rst_seq,
//     .set_addr_win_seq = __ssd1351_set_addr_win_seq,
// };


// static void __ssd1351_init_hw(ssd1351_t *self) {
//     // display_bus_reset(&self->display.bus);
    
//     sleep_ms(300);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xfd, 0x12 }, 2);  // unlock driver
//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xfd, 0xb1 }, 2);  // unlock driver
//     // display_bus_write_cmd_byte(&self->display.bus, 0x12);
    
//     display_bus_write_cmd_byte(&self->display.bus, 0xa4); // display off
//     display_bus_write_cmd_byte(&self->display.bus, 0xae);  // sleep mode on


//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0x15, 0x00, 0x7f }, 3);  // set column address
//     // display_bus_write_cmd_byte(&self->display.bus, 0x15);    //   set column address
//     // display_bus_write_cmd_byte(&self->display.bus, 0x00);    //  start column   0
//     // display_bus_write_cmd_byte(&self->display.bus, 0x7f);    //  end column   127

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0x75, 0x00, 0x7f }, 3);  // set row address
//     // display_bus_write_cmd_byte(&self->display.bus, 0x75);    //   set row address
//     // display_bus_write_cmd_byte(&self->display.bus, 0x00);    //  start row   0
//     // display_bus_write_cmd_byte(&self->display.bus, 0x7f);    //  end row   127


//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xb2, 0xa4, 0x00, 0x00 }, 4);  // display enhancement
//     // display_bus_write_cmd_byte(&self->display.bus, 0xb2);  // display enhancement
//     // display_bus_write_cmd_byte(&self->display.bus, 0xa4);
//     // display_bus_write_cmd_byte(&self->display.bus, 0x00);
//     // display_bus_write_cmd_byte(&self->display.bus, 0x00);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xb3, 0xF0 }, 2);  // set dclk
//     // display_bus_write_cmd_byte(&self->display.bus, 0xb3);  // set dclk
//     // display_bus_write_cmd_byte(&self->display.bus, 0xF1);  //80Hz:0xc1 90Hz:0xe1   100Hz:0x00   110Hz:0x30 120Hz:0x50   130Hz:0x70     01

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xca, 0x7f }, 2);  // set multiplex ratio
//     // display_bus_write_cmd_byte(&self->display.bus, 0xca);    // set multiplex ratio
//     // display_bus_write_cmd_byte(&self->display.bus, 0x7f);    

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xa0, 0x51 }, 2);  // segment remap
//     // display_bus_write_cmd_byte(&self->display.bus, 0xa0);   // segment remap
//     // display_bus_write_cmd_byte(&self->display.bus, 0x51);   //51

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xa1, 0x40 }, 2);  // start line
//     // display_bus_write_cmd_byte(&self->display.bus, 0xa1);  // start line
//     // display_bus_write_cmd_byte(&self->display.bus, 0x00);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xa2, 0x40 }, 2);  // display offset
//     // display_bus_write_cmd_byte(&self->display.bus, 0xa2);  // display offset
//     // display_bus_write_cmd_byte(&self->display.bus, 0x00);

//     // display_bus_write_cmd_byte(&self->display.bus, 0xb5);  // set gpio
//     // display_bus_write_cmd_byte(&self->display.bus, 0x00);  // GPIO0/1 input disabled

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xab, 0x01 }, 2);  // function select
//     // display_bus_write_cmd_byte(&self->display.bus, 0xab);  // function select
//     // display_bus_write_cmd_byte(&self->display.bus, 0x01);  // 

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xb1, 0x32 }, 2);  // set phase length / precharge
//     // display_bus_write_cmd_byte(&self->display.bus, 0xb1);  // set phase length / precharge
//     // display_bus_write_cmd_byte(&self->display.bus, 0x32);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xbb, 0x1f }, 2);  // set precharge level
//     // display_bus_write_cmd_byte(&self->display.bus, 0xbb);  // set precharge level
//     // display_bus_write_cmd_byte(&self->display.bus, 0x1f);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xbe, 0x05 }, 2);  // vcomm-h level
//     // display_bus_write_cmd_byte(&self->display.bus, 0xbe); // vcomm-h level
//     // display_bus_write_cmd_byte(&self->display.bus, 0x05);

//     display_bus_write_cmd_byte(&self->display.bus, 0xa6);    // display on - normal

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xc1, 0x8a, 0x51, 0x8a }, 4);  // set color contrast control
//     // display_bus_write_cmd_byte(&self->display.bus, 0xc1);  // set color contrast control
//     // display_bus_write_cmd_byte(&self->display.bus, 0x8a);
//     // display_bus_write_cmd_byte(&self->display.bus, 0x51);
//     // display_bus_write_cmd_byte(&self->display.bus, 0x8a);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xc7, 0x0f }, 2);  // set master contrast control
//     // display_bus_write_cmd_byte(&self->display.bus, 0xc7);  // set master contrast control
//     // display_bus_write_cmd_byte(&self->display.bus, 0x0f);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xb4, 0xa0, 0xb5, 0x55 }, 4);  // set VSL segment low voltage
//     // display_bus_write_cmd_byte(&self->display.bus, 0xb4); // set VSL segment low voltage
//     // display_bus_write_cmd_byte(&self->display.bus, 0xa0);
//     // display_bus_write_cmd_byte(&self->display.bus, 0xb5);
//     // display_bus_write_cmd_byte(&self->display.bus, 0x55);

//     display_bus_write_cmd(&self->display.bus, (byte_t[]) { 0xb6, 0x01 }, 2);  // set precharge 2
//     // display_bus_write_cmd_byte(&self->display.bus, 0xb6); // set precharge 2
//     // display_bus_write_cmd_byte(&self->display.bus, 0x01);


//     // display_bus_write_cmd_byte(&self->display.bus, 0xa5); // display on - GS63
//     // display_bus_write_cmd_byte(&self->display.bus, 0xa6);    // display on - normal
//     // display_bus_write_cmd_byte(&self->display.bus, 0xa7);    // display on - inverse

//     sleep_ms(200);

//     display_bus_write_cmd_byte(&self->display.bus, 0xaf); // sleep mode off

// }

// static code_t __ssd1351_set_addr_win(display_t *display, display_dim_t x0, 
//     display_dim_t y0, display_dim_t w, display_dim_t h) {
//     // TODO: this check is generic to all displays, centralize it
//     if (x0 + w > rect2_width(&display->surface.rect) || 
//         y0 + (h - 1) > rect2_height(&display->surface.rect)) {
//         return CODE_OUT_OF_BOUNDS;
//     }

//     display_bus_write_cmd(&display->bus, (byte_t[]) { 0x15, x0, x0 + (w - 1) }, 3);
//     // display_bus_write_cmd_byte(&display->bus, x0);
//     // display_bus_write_cmd_byte(&display->bus, x0 + (w - 1));
//     display_bus_write_cmd(&display->bus, (byte_t[]) { 0x75, y0, y0 + (h - 1) }, 3);
//     // display_bus_write_cmd_byte(&display->bus, 0x75);
//     // display_bus_write_cmd_byte(&display->bus, y0);
//     // display_bus_write_cmd_byte(&display->bus, y0 + (h - 1));
//     display_bus_write_cmd_byte(&display->bus, 0x5c); // write ram

//     return CODE_SUCCESS;
// }

// void ssd1351_init(ssd1351_t *self, display_dim_t width, display_dim_t height) {

// }

// void ssd1351_init(ssd1351_t *self, display_dim_t width, display_dim_t height, 
//     display_bus_interface_t bus_interface, void *bus_impl, io_pin_t *dc, io_pin_t *rst) {

//     color_modes_t color_modes = {
//         .len = 3,
//         .modes = (color_mode_t[]){
//             COLOR_MODE_RGB444,
//             COLOR_MODE_RGB565,
//             COLOR_MODE_RGB666
//         }
//     };

//     // display_init(&self->display, self, width, height, color_modes, COLOR_MODE_RGB565, 
//     //     DISPLAY_BUS_INTERFACE_SPI4, bus_impl, MHZ(1),
//     //     dc, rst, 
//     //     __ssd1351_set_addr_win,
//     //     NULL);
    
//     self->display.bus.rst_interval_ms = 500;

//     __ssd1351_init_hw(self);
// }


display_driver_t display_driver_ssd1351 = {
    debug_name_init("ssd1351_driver")
    .width = SSD1351_DRIVER_WIDTH,
    .height = SSD1351_DRIVER_HEIGHT,
    .supported_interfaces = {
        .interfaces = (display_bus_interface_t[]){
            DISPLAY_BUS_INTERFACE_PARALLEL6800,
            DISPLAY_BUS_INTERFACE_PARALLEL8080,
            DISPLAY_BUS_INTERFACE_SPI4,
            DISPLAY_BUS_INTERFACE_SPI3,
            DISPLAY_BUS_INTERFACE_I2C
        },
        .len = 5,
    },
    .max_speed_hz = FREQ_MHZ(10),
    .supported_color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_RGB565,
            COLOR_MODE_RGB444,
            COLOR_MODE_RGB666
        }
    },
    .mode_change = {
        .mode_change_type = DBUS_MODE_CHANGE_TYPE_PIN,
        .pins_cad = DBUS_CAD_011,
    },
    .default_color_mode = COLOR_MODE_RGB565,
    // the remap command (0xa0) in the init sequence has bit 0 clear: horizontal increment
    .default_addressing_mode = DISPLAY_ADDRESSING_MODE_HORIZONTAL,
    .init_seq = __ssd1351_std_init_seq,
    .set_addr_win_seq = __ssd1351_set_addr_win_seq,
    // use default sequences for the rest
    .reset_seq = NULL,
    .select_seq = NULL,
    .deselect_seq = NULL,
    .rst_mode = IO_PIN_ACTIVE_LOW,
    .cs_mode = IO_PIN_ACTIVE_LOW,
    .use_seq_for_pin_ops = false,
    .rst_interval_ms = 200,
};

#endif