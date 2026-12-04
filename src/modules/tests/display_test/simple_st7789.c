#include "t3/modules/tests/display_test/module.h"
#include "t3/ic/displays/st7789v2.h"
#include "t3/rand.h"


static canvas_t canvas;
static display_t display;
static st7789v2_t st7789v2;
static spi_bus_t *spi = NULL;
static spi_master_t spi_master;
static spi_slave_t spi_slave;
static spi_device_t spi_device;
static component_log_t __dbus_log;
static frame_buf_t __frame_buf;

code_t __simple_st7789_test() {
    spi = board_get_spi(sys.board, 0);
    validate_not_null(spi);
    spi_bus_activate_master(spi, &spi_master,
        board_get_pin(sys.board, DISPLAY_ST7789_SCK(0), PIN_NUM_SCHEME_GPIO),
        board_get_pin(sys.board, DISPLAY_ST7789_SDA(0), PIN_NUM_SCHEME_GPIO),
        NULL, SPI_MASTER_FLAG_AUTO_SET_TARGET);

    spi_slave_init(&spi_slave, spi, &spi_device,
                    board_get_pin(sys.board, DISPLAY_ST7789_CS(0), PIN_NUM_SCHEME_GPIO),
                    IO_PIN_ACTIVE_LOW, SPI_SLAVE_FLAG_AUTO_SELECT, NULL, NULL);

    spi_master_add_slave(spi->local_device.master, &spi_slave);

    display_config_t config = DISPLAY_CONFIG(
        .resolution = &SIZE2(DISPLAY_ST7789_SPI0_WIDTH, DISPLAY_ST7789_SPI0_HEIGHT),
        .bus_params = {
            .log = &__dbus_log,
        }
    );
    try_fail(st7789v2_spi4_init(&st7789v2, &display, &spi_slave, 
                board_get_pin(sys.board, DISPLAY_ST7789_DC(0), PIN_NUM_SCHEME_GPIO), 
                board_get_pin(sys.board, DISPLAY_ST7789_RST(0), PIN_NUM_SCHEME_GPIO),
                board_get_pin(sys.board, DISPLAY_ST7789_BLK(0), PIN_NUM_SCHEME_GPIO), 
                &config));
    display.set_backlight(&display, 1.0f);

    frame_buf_config_t fb_config = FRAME_BUF_CONFIG(
        .buffer_offset = 0,
        .double_buffer = false,
        .addressing_mode = display_driver_st7789v2.default_addressing_mode,
        .display = &display
    );
    frame_buf_init(&__frame_buf, DISPLAY_ST7789_WIDTH(0), DISPLAY_ST7789_HEIGHT(0), display_driver_st7789v2.default_color_mode, &fb_config);

    canvas_init(&canvas, &__frame_buf.surface, NULL);
    info("Filling canvas with red");
    canvas_fill(&canvas, COLOR_RED);

    frame_buf_write(&__frame_buf);

    return CODE_SUCCESS;
}





io_pin_t *dc_pin;
io_pin_t *rst_pin;
io_pin_t *blk_pin;
static byte_t __color_buf[4];


static void __reset() {
    rst_pin->value.set(rst_pin, true);
    wait_ms(1);
    rst_pin->value.set(rst_pin, false);
    wait_ms(1);
    rst_pin->value.set(rst_pin, true);
    wait_ms(5);
}

static void __write_byte(uint8_t byte) {
    spi_bus_write(spi_slave.bus, &byte, 1);
}

static void __write_command(uint8_t value) {
    spi_slave_select(&spi_slave, true, false);
    dc_pin->value.set(dc_pin, false);
    __write_byte(value);
    dc_pin->value.set(dc_pin, true);
    spi_slave_select(&spi_slave, false, false);
}

static void __write_data(uint8_t value) {
    dc_pin->value.set(dc_pin, true);
    spi_slave_select(&spi_slave, true, false);
    __write_byte(value);
    spi_slave_select(&spi_slave, false, false);
}

static void __write_addr(uint16_t addr1, uint16_t addr2) {
    static uint8_t byte[4];
    byte[0] = (addr1 >> 8) & 0xFF;
    byte[1] = addr1 & 0xFF;
    byte[2] = (addr2 >> 8) & 0xFF;
    byte[3] = addr2 & 0xFF;

    dc_pin->value.set(dc_pin, true);
    spi_bus_write(spi, byte, 4);
}

static void __write_color(color_t color, uint16_t size) {
    len_t px_cnt;
    slen_t bpp;
    color_t backcolor = color_random(COLOR_MODE_RGB565);

    color_get_bytes(&backcolor, COLOR_MODE_RGB565, &px_cnt, &bpp, __color_buf);

    uint8_t byte[(bpp / 8) * size];
    
    int index = 0;
    for (int i = 0; i < size; i++) {
        byte[index++] = __color_buf[0];
        byte[index++] = __color_buf[1];
    }

    dc_pin->value.set(dc_pin, true);
    spi_bus_write(spi, byte, size * 2);
}

static void __draw_filled_rect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, color_t color) {
    spi_slave_select(&spi_slave, true, false);
    dc_pin->value.set(dc_pin, false);
    __write_byte(ST7789_CASET);
    dc_pin->value.set(dc_pin, true);
    __write_addr(x1, x2);

    dc_pin->value.set(dc_pin, false);
    __write_byte(ST7789_RASET);  // set Page(y) address
    dc_pin->value.set(dc_pin, true);
    __write_addr(y1, y2);
    dc_pin->value.set(dc_pin, false);
    __write_byte(ST7789_RAMWR);  // begin a write to memory
    dc_pin->value.set(dc_pin, true);

    for (int i = x1; i <= x2; i++) {
        uint16_t size = y2 - y1 + 1;
        __write_color(color, size);
    }
    spi_slave_select(&spi_slave, false, false);
}

static void __init() {
    __reset();

    __write_command(ST7789_SLPOUT);  // Sleep out
    wait_ms(120);                           // NOLINT

    __write_command(ST7789_NORON);  // Normal display mode on

    // *** display and color format setting ***
    __write_command(ST7789_MADCTL);
    __write_data(ST7789_MADCTL_COLOR_ORDER);

    // JLX240 display datasheet
    __write_command(0xB6);
    __write_data(0x0A);
    __write_data(0x82);

    __write_command(ST7789_COLMOD);
    __write_data(0x55);
    wait_ms(10);

    // *** ST7789V Frame rate setting ***
    __write_command(ST7789_PORCTRL);
    __write_data(0x0c);
    __write_data(0x0c);
    __write_data(0x00);
    __write_data(0x33);
    __write_data(0x33);

    __write_command(ST7789_GCTRL);  // Voltages: VGH / VGL
    __write_data(0x35);

    // *** ST7789V Power setting ***
    __write_command(ST7789_VCOMS);
    __write_data(0x28);  // JLX240 display datasheet

    __write_command(ST7789_LCMCTRL);
    __write_data(0x0C);

    __write_command(ST7789_VDVVRHEN);
    __write_data(0x01);
    __write_data(0xFF);

    __write_command(ST7789_VRHS);  // voltage VRHS
    __write_data(0x10);

    __write_command(ST7789_VDVS);
    __write_data(0x20);

    __write_command(ST7789_FRCTRL2);
    __write_data(0x0f);

    __write_command(ST7789_PWCTRL1);
    __write_data(0xa4);
    __write_data(0xa1);

    // *** ST7789V gamma setting ***
    __write_command(ST7789_PVGAMCTRL);
    __write_data(0xd0);
    __write_data(0x00);
    __write_data(0x02);
    __write_data(0x07);
    __write_data(0x0a);
    __write_data(0x28);
    __write_data(0x32);
    __write_data(0x44);
    __write_data(0x42);
    __write_data(0x06);
    __write_data(0x0e);
    __write_data(0x12);
    __write_data(0x14);
    __write_data(0x17);

    __write_command(ST7789_NVGAMCTRL);
    __write_data(0xd0);
    __write_data(0x00);
    __write_data(0x02);
    __write_data(0x07);
    __write_data(0x0a);
    __write_data(0x28);
    __write_data(0x31);
    __write_data(0x54);
    __write_data(0x47);
    __write_data(0x0e);
    __write_data(0x1c);
    __write_data(0x17);
    __write_data(0x1b);
    __write_data(0x1e);

    __write_command(ST7789_INVON);

    wait_ms(120);  // NOLINT

    // Clear display - ensures we do not see garbage at power-on
    __draw_filled_rect(0, 0, DISPLAY_ST7789_SPI0_WIDTH, DISPLAY_ST7789_SPI0_HEIGHT, 0xffff);

    wait_ms(120);  // NOLINT

    __write_command(ST7789_DISPON);  // Display on
    wait_ms(120);                           // NOLINT

    blk_pin->value.set(blk_pin, true);
}


static code_t __run_test() {
    color_t backcolor = color_random(COLOR_MODE_RGB565);

    __draw_filled_rect(0, 0, DISPLAY_ST7789_SPI0_WIDTH, DISPLAY_ST7789_SPI0_HEIGHT, backcolor);
    return CODE_SUCCESS;
}

code_t simple_st7789_test() {
    if (spi == NULL) {
        spi = board_get_spi(sys.board, 0);
        validate_not_null(spi);
        spi_bus_activate_master(spi, &spi_master,
            board_get_pin(sys.board, DISPLAY_ST7789_SCK(0), PIN_NUM_SCHEME_GPIO),
            board_get_pin(sys.board, DISPLAY_ST7789_SDA(0), PIN_NUM_SCHEME_GPIO),
            NULL, SPI_MASTER_FLAG_AUTO_SET_TARGET);

        spi_slave_init(&spi_slave, spi, &spi_device,
                    board_get_pin(sys.board, DISPLAY_ST7789_CS(0), PIN_NUM_SCHEME_GPIO),
                    IO_PIN_ACTIVE_LOW, SPI_SLAVE_FLAG_AUTO_SELECT, NULL, NULL);

        try_fail(spi_master_add_slave(&spi_master, &spi_slave));
                    
        dc_pin = board_get_pin(sys.board, DISPLAY_ST7789_DC(0), PIN_NUM_SCHEME_GPIO);
        io_pin_config_out(dc_pin, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, IO_PIN_ACTIVE_LOW, true);

        rst_pin = board_get_pin(sys.board, DISPLAY_ST7789_RST(0), PIN_NUM_SCHEME_GPIO);
        io_pin_config_out(rst_pin, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, IO_PIN_ACTIVE_LOW, true);

        blk_pin = board_get_pin(sys.board, DISPLAY_ST7789_BLK(0), PIN_NUM_SCHEME_GPIO);
        io_pin_config_out(blk_pin, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, IO_PIN_ACTIVE_HIGH, true);
        
        // display_config_t config = DISPLAY_CONFIG(
        //     .resolution = &SIZE2(DISPLAY_ST7789_SPI0_WIDTH, DISPLAY_ST7789_SPI0_HEIGHT),
        //     .init_display = false,
        // );
        // try_fail(st7789v2_init(&st7789v2, &display, dc_pin, rst_pin, blk_pin, &config));
        
        __init();
    }

    return __run_test();
}


