// Bring-up check for an ST7789 panel that stays dark. Enabled with CFG_MOD_ST7789_DIAG
// in module.h. It does not use display_t, display_bus or the display manager: only the
// SPI bus and plain GPIO, so that a panel or wiring problem can be told apart from a
// problem in the display code.
//
// Each stage is something a person can see without knowing what the pixel data should
// look like, and each one is announced on the serial log:
//
//   1. BACKLIGHT  BLK is driven as a plain GPIO (no PWM): on 1 s, off 1 s, three times.
//                 The panel is not initialised here. Shows that BLK is wired to the pin
//                 we think it is, and which level turns the light on.
//   2. INVERT     Reset, sleep out, display on, then inversion on/off once a second,
//                 three times. The whole panel flips between two states whatever is in
//                 its RAM. Shows that commands reach the controller.
//   3. FILL       The whole controller RAM (240x320, so panel offsets don't matter) is
//                 filled with red, green, blue. Shows that pixel data reaches the RAM.
//   4. WINDOW     RAM is black, then the window the panel is assumed to show
//                 (DISPLAY_ST7789_SPI0_WIDTH x HEIGHT, centred) is filled white, with a
//                 one-pixel red border just inside it. A complete red border on all four
//                 sides means the offsets are right.
//   5. BLK LEVELS With that picture still up: BLK driven high, released (input, no pull),
//                 and driven low, 3 s each. Shows which state the backlight is brightest
//                 in.
//
// Then it repeats from stage 2.

#include "t3/modules/tests/display_test/module.h"
#include "t3/io/spi.h"

#if CFG_MOD_ST7789_DIAG

#define DIAG_SPI_BAUDRATE 1000000
#define DIAG_RAM_WIDTH 240
#define DIAG_RAM_HEIGHT 320
#define DIAG_WIN_X ((DIAG_RAM_WIDTH - DISPLAY_ST7789_SPI0_WIDTH) / 2)
#define DIAG_WIN_Y ((DIAG_RAM_HEIGHT - DISPLAY_ST7789_SPI0_HEIGHT) / 2)

#define RGB565_BLACK 0x0000
#define RGB565_WHITE 0xFFFF
#define RGB565_RED   0xF800
#define RGB565_GREEN 0x07E0
#define RGB565_BLUE  0x001F

static spi_bus_t *__spi = NULL;
static spi_master_t __master;
static spi_slave_t __slave;
static spi_device_t __device;
static io_pin_t *__dc;
static io_pin_t *__rst;
static io_pin_t *__blk;
static byte_t __row[DIAG_RAM_WIDTH * 2];

static void __write(bool is_data, byte_t *buf, len_t len) {
    __dc->value.set(__dc, is_data);
    spi_slave_select(&__slave, true, false);
    spi_bus_write(__spi, buf, len);
    spi_slave_select(&__slave, false, false);
}

static void __cmd(byte_t cmd) {
    __write(false, &cmd, 1);
}

static void __data1(byte_t value) {
    __write(true, &value, 1);
}

static void __set_window(uint16_t x0, uint16_t y0, uint16_t w, uint16_t h) {
    uint16_t x1 = x0 + w - 1;
    uint16_t y1 = y0 + h - 1;
    __cmd(0x2A);
    __write(true, (byte_t[]){ x0 >> 8, x0 & 0xFF, x1 >> 8, x1 & 0xFF }, 4);
    __cmd(0x2B);
    __write(true, (byte_t[]){ y0 >> 8, y0 & 0xFF, y1 >> 8, y1 & 0xFF }, 4);
    __cmd(0x2C);
}

static void __fill(uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, uint16_t color) {
    for (uint16_t i = 0; i < w; i++) {
        __row[i * 2] = color >> 8;
        __row[i * 2 + 1] = color & 0xFF;
    }
    __set_window(x0, y0, w, h);
    for (uint16_t y = 0; y < h; y++) {
        __write(true, __row, w * 2);
    }
}

code_t st7789_diag_init() {
    board_t *board = board_get_local();

    __spi = board_get_spi(board, 0);
    validate_not_null(__spi);

    try_fail(spi_bus_activate_master(__spi, &__master,
        board_get_pin(board, DISPLAY_ST7789_SPI0_SCK, PIN_NUM_SCHEME_GPIO),
        board_get_pin(board, DISPLAY_ST7789_SPI0_SDA, PIN_NUM_SCHEME_GPIO),
        NULL, SPI_MASTER_FLAG_AUTO_SET_TARGET));

    serial_config_t config = SERIAL_CONFIG(.baudrate = DIAG_SPI_BAUDRATE);
    try_fail(spi_slave_init(&__slave, __spi, &__device,
        board_get_pin(board, DISPLAY_ST7789_SPI0_CS, PIN_NUM_SCHEME_GPIO),
        IO_PIN_ACTIVE_LOW, SPI_SLAVE_FLAG_NONE, "st7789_diag", &config));
    try_fail(spi_master_add_slave(&__master, &__slave));

    __dc = board_get_pin(board, DISPLAY_ST7789_SPI0_DC, PIN_NUM_SCHEME_GPIO);
    __rst = board_get_pin(board, DISPLAY_ST7789_SPI0_RST, PIN_NUM_SCHEME_GPIO);
    __blk = board_get_pin(board, DISPLAY_ST7789_SPI0_BLK, PIN_NUM_SCHEME_GPIO);
    validate_not_null(__dc, __rst, __blk);

    io_pin_config_out(__dc, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);
    io_pin_config_out(__rst, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, true);
    io_pin_config_out(__blk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);

    info("DIAG 1 BACKLIGHT: gpio%d as a plain output, 3 x (1 s high, 1 s low). panel not initialised", DISPLAY_ST7789_SPI0_BLK);
    for (int i = 0; i < 3; i++) {
        __blk->value.set(__blk, true);
        info("DIAG 1   BLK high");
        sleep_ms(1000);
        __blk->value.set(__blk, false);
        info("DIAG 1   BLK low");
        sleep_ms(1000);
    }
    __blk->value.set(__blk, true);
    info("DIAG 1   BLK high, and it stays high from here on");

    return CODE_SUCCESS;
}

code_t st7789_diag_cycle() {
    info("DIAG 2 INVERT: reset, sleep out, display on, then inversion on/off 3 x at 1 s");
    __rst->value.set(__rst, true);
    sleep_ms(100);
    __rst->value.set(__rst, false);
    sleep_ms(100);
    __rst->value.set(__rst, true);
    sleep_ms(150);

    __cmd(0x11);            // SLPOUT
    sleep_ms(120);
    __cmd(0x3A);            // COLMOD: 16 bits per pixel
    __data1(0x55);
    __cmd(0x36);            // MADCTL: no mirroring, RGB
    __data1(0x00);
    __cmd(0x13);            // NORON
    __cmd(0x29);            // DISPON
    sleep_ms(20);

    for (int i = 0; i < 3; i++) {
        __cmd(0x21);        // INVON
        info("DIAG 2   inversion on");
        sleep_ms(1000);
        __cmd(0x20);        // INVOFF
        info("DIAG 2   inversion off");
        sleep_ms(1000);
    }
    __cmd(0x21);            // IPS panels want inversion on for true colours

    info("DIAG 3 FILL: whole controller RAM (240x320) red, then green, then blue");
    __fill(0, 0, DIAG_RAM_WIDTH, DIAG_RAM_HEIGHT, RGB565_RED);
    info("DIAG 3   red");
    sleep_ms(1500);
    __fill(0, 0, DIAG_RAM_WIDTH, DIAG_RAM_HEIGHT, RGB565_GREEN);
    info("DIAG 3   green");
    sleep_ms(1500);
    __fill(0, 0, DIAG_RAM_WIDTH, DIAG_RAM_HEIGHT, RGB565_BLUE);
    info("DIAG 3   blue");
    sleep_ms(1500);

    info("DIAG 4 WINDOW: black RAM, then %dx%d at %d,%d white with a red border", DISPLAY_ST7789_SPI0_WIDTH,
        DISPLAY_ST7789_SPI0_HEIGHT, DIAG_WIN_X, DIAG_WIN_Y);
    __fill(0, 0, DIAG_RAM_WIDTH, DIAG_RAM_HEIGHT, RGB565_BLACK);
    __fill(DIAG_WIN_X, DIAG_WIN_Y, DISPLAY_ST7789_SPI0_WIDTH, DISPLAY_ST7789_SPI0_HEIGHT, RGB565_RED);
    __fill(DIAG_WIN_X + 1, DIAG_WIN_Y + 1, DISPLAY_ST7789_SPI0_WIDTH - 2, DISPLAY_ST7789_SPI0_HEIGHT - 2, RGB565_WHITE);
    info("DIAG 4   window drawn");
    sleep_ms(2000);

    // the picture from stage 4 stays up, so the brightness of each state can be compared
    info("DIAG 5 BLK LEVELS: 3 s each of driven high, released (input, no pull), driven low");
    io_pin_config_out(__blk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);
    info("DIAG 5   BLK driven high");
    sleep_ms(3000);
    io_pin_config_in(__blk, IO_PIN_FUNC_GPIO, IO_PULL_NONE, true);
    info("DIAG 5   BLK released");
    sleep_ms(3000);
    io_pin_config_out(__blk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    info("DIAG 5   BLK driven low");
    sleep_ms(3000);
    io_pin_config_out(__blk, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);

    return CODE_SUCCESS;
}

#endif
