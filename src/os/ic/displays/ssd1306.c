#include "t3/ic/displays/ssd1306.h"


#if OS_CAPS(IC_DISPLAYS_SSD1306)


// Which way up the picture is, is two settings of the controller:
//  - segment remap (0xa0 / 0xa1): the order of the columns, left to right
//  - COM scan direction (0xc0 / 0xc8): the order of the rows, top to bottom
// Changing both turns the picture by 180 degrees. Changing one mirrors it.
//
// Rotation 0 is 0xa1 + 0xc8, which is upright on the common 0.96" 128x64 module with
// its pin header at the top. A module that is built the other way round needs
// DRAWING_SURFACE_ROTATION_180 (or these two swapped, if that turns out to be common).
#define SSD1306_SEG_REMAP_ROT0   0xa1
#define SSD1306_COM_SCAN_ROT0    0xc8
#define SSD1306_SEG_REMAP_ROT180 0xa0
#define SSD1306_COM_SCAN_ROT180  0xc0

static const byte_t __ssd1306_init_seq[] = {
    DBUS_BEGIN_SEQ(),           /* enable chip, delay is part of the transfer start */
    
    DBUS_C(0xae),              /* display off */
    DBUS_CA(0xd5, 0x80),		/* clock divide ratio (0x0=1) and oscillator frequency (0x8) */
    DBUS_CA(0xa8, 0x3f),		/* multiplex ratio: self.height - 1 */
    DBUS_CA(0xd3, 0x00),		/* display offset */
    DBUS_C(0x40),		                /* set display start line to 0 */
    DBUS_CA(0x8d, 0x14),		/* [2] charge pump setting (p62): 0x14 enable, 0x10 disable, SSD1306 only, should be removed for SH1106 */
    /* these two are rotation 0. __ssd1306_set_rotation sends the other pair for 180. */
    DBUS_C(SSD1306_SEG_REMAP_ROT0),		/* segment remap a0/a1 */
    DBUS_C(SSD1306_COM_SCAN_ROT0),		/* c0: scan dir normal, c8: reverse */
    DBUS_CA(0xda, 0x12),		/* com pin HW config, sequential com pin config (bit 4), disable left/right remap (bit 5) */
    DBUS_CA(0x81, 0xff), 		/* [2] set contrast control */
    DBUS_CA(0xd9, 0xf1), 		/* [2] pre-charge period 0x22/f1*/
    DBUS_CA(0xdb, 0x30), 		/* vcomh deselect level */  
    DBUS_C(0xa4),				/* output ram to display */
    DBUS_C(0xa6),	
    DBUS_DLY(100),			/* none inverted normal display mode */
    DBUS_C(0xaf),		                /* display on */
    DBUS_DLY(100),			/* none inverted normal display mode */
    DBUS_CA(0x20, 0x00),		/* horizontal addressing mode */


    DBUS_END_SEQ()             			/* end of sequence */
};


static len_t __calc_px_buf_size(display_t *display, size2_t area) {
    if (display == NULL) {
        error(CODE_NULL_REF, "display is NULL");
        return 0;
    }
    if (area.width == 0 || area.height == 0) {
        error(CODE_INVALID_SIZE, "area width or height is 0");
        return 0;
    }
    divmodu32_result_t divmod = divmodu32(area.width * area.height, 8);
    if (divmod.remainder != 0) {
        return divmod.quotient + 1 + 1; // +1 for the extra bits, +1 for the data/command mode byte
    } else {
        return divmod.quotient + 1; // +1 for the data/command mode byte
    }
}

static byte_t *__alloc_px_buf(display_t *display, size_t buf_size) {
    // if (buf_size == 0 || buf_size <= CFG_IC_DISPLAYS_PX_BUF_MAX_STACK_SIZE) {
    //     // we want to use stack allocation for small buffers
    //     return NULL;
    // }
    return (byte_t *)MALLOC0(buf_size + 1); // +1 for the data/command mode byte
}

static byte_t *__init_px_buf(display_t *display, byte_t *buf, len_t buf_size) {
    if (buf == NULL) {
        error(CODE_NULL_REF, "buf is NULL");
        return NULL;
    }
    // memset should happen in the calling function since we don't know anything about
    // the color data it wants to initialize with
    // memset(buf, 0x00, buf_size);
    buf[0] = 0x40; // set to data mode by default
    
    return buf + 1; // return start_pointer to the pixel data, skipping the mode byte
}

static byte_t __get_i2c_ctrl_byte(display_t *display, bool is_data) {
    // https://nnarain.github.io/2020/12/01/SSD1306-OLED-Display-Driver-using-I2C.html
    // https://electronics.stackexchange.com/questions/411116/not-understanding-ssd1306-oled-display-datasheet
    //=========================================================================================
    // must send a control byte with Co=0, and D/C=1 (0b01000000 / 0x40)
    //=========================================================================================
    // Co is a continuation bit. If set to 1, the controller expects another control byte in this I2C write cycle. If set to 0, the controller will not expect to receive another control byte in this I2C write cycle.
    // Co = 0, D/C = 0: Next byte(s) are command (non-graphics) data, after which I2C stop condition is expected
    // Co = 1, D/C = 0: Next byte(s) are command (non-graphics) data, after which another control byte is expected
    // Co = 0, D/C = 1: Next byte(s) are graphs data, after which I2C stop condition is expected
    // Co = 1, D/C = 1: Is illegal combination (I think)
    //=========================================================================================

    // code_t result = display_bus_write_data(&self->bus, px_data, __total_px);
    // ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
    // i think the current problem is in display.c::524 (above) ^^
    // __total_px doesn't account for the control byte, so when we write 1 px, we're
    // only sending the control byte but not the data byte...

    if (is_data) {
        return 0x40; // Co=0, D/C=1
    } else {
        return 0x00; // Co=0, D/C=0
    }
}


display_driver_t display_driver_ssd1306 = {
    debug_name_init("ssd1306_driver")
    .width = SSD1306_DRIVER_WIDTH,
    .height = SSD1306_DRIVER_HEIGHT,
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
    .max_speed_hz = FREQ_KHZ(400),
    .supported_color_modes = {
        .len = 1,
        .modes = (color_mode_t[]){
            COLOR_MODE_MONO
        }
    },
    .supported_addressing_modes = DISPLAY_ADDRESSING_MODE_ALL,
    .default_addressing_mode = DISPLAY_ADDRESSING_MODE_HORIZONTAL,
    .mode_change = {
        .mode_change_type = DBUS_MODE_CHANGE_TYPE_BYTE,
        .bytes = {
            .cmd_mode_byte = NULLABLE(uint8, 0x00),
            .args_mode_byte = NULLABLE(uint8, 0x00),
            .data_mode_byte = NULLABLE_EMPTY(uint8), // it is set in __ssd1306_set_addr_win_seq
        }
    },
    .init_seq = __ssd1306_init_seq,
    .set_addr_win_seq = __ssd1306_set_addr_win_seq,
    // use default sequences for the rest
    .reset_seq = NULL,
    // .cmd_mode_seq = __ssd1306_cmd_mode_seq,
    .select_seq = NULL,
    .deselect_seq = NULL,
    // .data_mode_seq = __ssd1306_data_mode_seq,
    // .cmd_mode = IO_PIN_ACTIVE_LOW,
    // .rst_mode = IO_PIN_ACTIVE_LOW,
    // .cs_mode = IO_PIN_ACTIVE_LOW,
    // .dbus_cad = DBUS_CAD_011,
    .use_seq_for_pin_ops = true,
    .rst_interval_ms = 200,
    // .serial_config = {
    //     .baudrate = FREQ_KHZ(100),
    //     .data_bits = SERIAL_DATABITS_8,
    //     .stop_bits = SERIAL_STOP_BITS_1,
    //     .parity = SERIAL_PARITY_NONE
    // }
    .alloc_px_buf = __alloc_px_buf,
    .calc_px_buf_size = __calc_px_buf_size,
    .init_px_buf = __init_px_buf,
    .get_i2c_ctrl_byte = __get_i2c_ctrl_byte,
};


static size_t __ssd1306_calc_frame_buf_size(display_t *display) {
    size2_t size = display_get_resolution(display);
    // each byte in the buffer represents 8 vertical pixels, so we divide the total "pixels" by 8
    // the +1 is specific to 1306 and i2c 2-wire interface... we need an extra byte to set the mode 
    // (data/command) for each transmission, and it needs to be contiguous with the data bytes,
    // so if we're using a frame buffer we need to allocate an extra byte at the start of the buffer
    // for this purpose, but not allow the frame_buf to use it for pixel data, the driver needs to internally
    // account for this offset when writing data from the frame buffer to the display as well as change
    // the byte depending on whether it's a command or data write. que pena.
    return ((size.width * size.height) / 8) + 1;
}

static memblock_t __ssd1306_alloc_frame_buf_bytes(display_t *display) {
    size_t buf_size = __ssd1306_calc_frame_buf_size(display);
    memblock_t memblock = MEMBLOCK_ALLOC0(buf_size);
    if (memblock.start == NULL || memblock.size < buf_size) {
        error(CODE_ALLOC_FAIL, "failed to alloc %d bytes for ssd1306 frame buffer", buf_size);
        return (memblock_t){0};
    }

    // first byte is reserved for the data/command mode byte, so we need to offset the start of the
    // frame buffer by 1 byte
    byte_t *buf_start = (byte_t *)memblock.start;
    buf_start[0] = 0x40; // set to data mode by default
    // memblock.start = &buf_start[1];
    // memblock.size = buf_size - 1;

    return memblock;
}

static code_t __ssd1306_init_frame_buf(display_t *display, frame_buf_t *frame_buf, frame_buf_config_t *config) {
    if (config == NULL) {
        config = &FRAME_BUF_CONFIG();
    }
    
    config->buffer_offset = 1; // reserve first byte for data/command mode
    return frame_buf_from_display(frame_buf, display, config);
}


// 0 and 180 only: the controller can reverse its columns and its rows, but it can't
// swap them, so 90 and 270 would have to be done by whoever fills the buffer (TODO.md).
//
// Can be called at any time, no re-init needed. The two commands don't act alike: the
// scan direction turns what is on the glass over at once, the segment remap only
// applies to bytes written after it. So the picture is right again with the next full
// frame, and until then it is mirrored. With a frame buffer that is the next frame.
static code_t __ssd1306_set_rotation(display_t *display, drawing_surface_rotation_t rotation) {
    validate_not_null(display);

    if (rotation != DRAWING_SURFACE_ROTATION_0 && rotation != DRAWING_SURFACE_ROTATION_180) {
        return error(CODE_UNSUPPORTED, "ssd1306: only rotation 0 and 180 are supported");
    }

    bool flip = rotation == DRAWING_SURFACE_ROTATION_180;

    try_fail(display_bus_run_seq(&display->bus, (byte_t[]) {
        DBUS_BEGIN_SEQ(),
        DBUS_C(flip ? SSD1306_SEG_REMAP_ROT180 : SSD1306_SEG_REMAP_ROT0),
        DBUS_C(flip ? SSD1306_COM_SCAN_ROT180 : SSD1306_COM_SCAN_ROT0),
        DBUS_END_SEQ()
    }, NULL));

    // the controller does the turning, so pixels keep their place in the buffer. this
    // only records the rotation (the size of the surface is the same at 0 and 180).
    return drawing_surface_rotate(&display->surface, rotation);
}

code_t ssd1306_init_i2c(display_t *self, i2c_slave_t *i2c_slave, display_config_t *params) {
    if (params == NULL) {
        params = &DISPLAY_CONFIG();
    }
        
    params->bus_params.interface = DISPLAY_BUS_INTERFACE_I2C;
    params->bus_params.impl = i2c_slave;

    params->calc_frame_buf_size = __ssd1306_calc_frame_buf_size;
    params->alloc_frame_buf_bytes = __ssd1306_alloc_frame_buf_bytes;
    params->init_frame_buf = __ssd1306_init_frame_buf;
    // display_init calls it after the init sequence when params->rotation is not 0
    params->set_rotation = __ssd1306_set_rotation;

    // the reset pin, if the module has one, is in params->bus_params.pins[DBUS_PINS_RST]
    return display_init_i2c(self, &display_driver_ssd1306, i2c_slave, NULL, params);
}

#endif