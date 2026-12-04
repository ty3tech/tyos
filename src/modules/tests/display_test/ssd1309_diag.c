// Bring-up check for an SSD1309 panel that stays dark. Enabled with CFG_MOD_SSD1309_DIAG
// in module.h. It uses no display code and no SPI peripheral: the five lines
// (DISPLAY_SPI1_SCK, _MOSI, _CS, _DC, _RST) are plain GPIO outputs and every byte is
// clocked out by hand at about 50 kHz. That takes the display stack, the SPI setup,
// DMA and the clock speed out of the question, so what is left is the wiring and the
// module.
//
// Each stage is announced on the serial log, and each is something a person can see:
//
//   1. ALL ON     Reset, then only "display on" (0xaf) and "all pixels on" (0xa5), with
//                 every other setting at its reset value. The whole panel should light
//                 for 3 s whatever is in its RAM. Nothing here depends on D/C going
//                 high or on pixel data. If this stays dark, commands do not reach the
//                 controller or the panel has no drive voltage.
//   2. INIT       Reset again, then the init values from Waveshare's own example for
//                 this module, "all pixels on" for 2 s, then back to showing the RAM.
//   3. FILL       RAM filled with 0xff (all lit) for 2 s, a checkerboard of 8x8 squares
//                 for 3 s, then 0x00 (dark) for 1 s. Shows that pixel data (D/C high)
//                 reaches the RAM.
//   4. INVERT     With the checkerboard back up: inverse/normal 3 x at 1 s.
//   5. CONTRAST   Checkerboard at contrast 0x01, 0x7f, 0xff for 2 s each.
//
// Then it repeats from stage 1.

#include "t3/modules/tests/display_test/module.h"

#if CFG_MOD_SSD1309_DIAG

#define DIAG_HALF_PERIOD_US 10
#define DIAG_WIDTH 128
#define DIAG_PAGES 8

static io_pin_t *__sck;
static io_pin_t *__mosi;
static io_pin_t *__cs;
static io_pin_t *__dc;
static io_pin_t *__rst;

static void __write(bool is_data, const byte_t *buf, len_t len) {
    __dc->value.set(__dc, is_data);
    __cs->value.set(__cs, false);
    sleep_us(DIAG_HALF_PERIOD_US);
    for (len_t i = 0; i < len; i++) {
        byte_t value = buf[i];
        // most significant bit first, taken by the controller on the rising clock edge
        for (int bit = 7; bit >= 0; bit--) {
            __mosi->value.set(__mosi, (value >> bit) & 1);
            sleep_us(DIAG_HALF_PERIOD_US);
            __sck->value.set(__sck, true);
            sleep_us(DIAG_HALF_PERIOD_US);
            __sck->value.set(__sck, false);
        }
    }
    sleep_us(DIAG_HALF_PERIOD_US);
    __cs->value.set(__cs, true);
    sleep_us(DIAG_HALF_PERIOD_US);
}

static void __cmd(byte_t cmd) {
    __write(false, &cmd, 1);
}

// a command and its argument. the SSD1309 takes both with D/C low
static void __cmd2(byte_t cmd, byte_t arg) {
    __write(false, (byte_t[]){ cmd, arg }, 2);
}

static void __reset() {
    __rst->value.set(__rst, true);
    sleep_ms(100);
    __rst->value.set(__rst, false);
    sleep_ms(100);
    __rst->value.set(__rst, true);
    sleep_ms(200);
}

// pattern: 0 = dark, 1 = all lit, 2 = checkerboard of 8x8 squares
static void __fill(int pattern) {
    static byte_t row[DIAG_WIDTH];
    __write(false, (byte_t[]){ 0x21, 0, DIAG_WIDTH - 1 }, 3);   // columns 0..127
    __write(false, (byte_t[]){ 0x22, 0, DIAG_PAGES - 1 }, 3);   // pages 0..7
    for (int page = 0; page < DIAG_PAGES; page++) {
        for (int x = 0; x < DIAG_WIDTH; x++) {
            if (pattern == 2) {
                row[x] = (((x / 8) + page) & 1) ? 0xff : 0x00;
            } else {
                row[x] = pattern ? 0xff : 0x00;
            }
        }
        __write(true, row, DIAG_WIDTH);
    }
}

code_t ssd1309_diag_init() {
    board_t *board = board_get_local();

    __sck = board_get_pin(board, DISPLAY_SPI1_SCK, PIN_NUM_SCHEME_GPIO);
    __mosi = board_get_pin(board, DISPLAY_SPI1_MOSI, PIN_NUM_SCHEME_GPIO);
    __cs = board_get_pin(board, DISPLAY_SPI1_CS, PIN_NUM_SCHEME_GPIO);
    __dc = board_get_pin(board, DISPLAY_SPI1_DC, PIN_NUM_SCHEME_GPIO);
    __rst = board_get_pin(board, DISPLAY_SPI1_RST, PIN_NUM_SCHEME_GPIO);
    validate_not_null(__sck, __mosi, __cs, __dc, __rst);

    // all active high, so value.set() takes the level on the wire
    io_pin_config_out(__sck, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    io_pin_config_out(__mosi, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    io_pin_config_out(__cs, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);
    io_pin_config_out(__dc, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    io_pin_config_out(__rst, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, true);

    info("SSD1309 DIAG: bit-banged on gpio SCK=%d MOSI=%d CS=%d DC=%d RST=%d, about %d kHz",
        DISPLAY_SPI1_SCK, DISPLAY_SPI1_MOSI, DISPLAY_SPI1_CS, DISPLAY_SPI1_DC, DISPLAY_SPI1_RST,
        1000 / (2 * DIAG_HALF_PERIOD_US));
    return CODE_SUCCESS;
}

code_t ssd1309_diag_cycle() {
    info("DIAG 1 ALL ON: reset, then only 0xaf (display on) and 0xa5 (all pixels on). whole panel lit for 3 s");
    __reset();
    __cmd(0xaf);
    __cmd(0xa5);
    sleep_ms(3000);
    __cmd(0xae);
    info("DIAG 1   display off");
    sleep_ms(1000);

    info("DIAG 2 INIT: reset, Waveshare's init values, all pixels on for 2 s");
    __reset();
    __cmd(0xae);            // display off
    __cmd(0x00);            // column start, low nibble
    __cmd(0x10);            // column start, high nibble
    __cmd2(0x20, 0x00);     // horizontal addressing mode
    __cmd(0xa6);            // normal, not inverse
    __cmd2(0xa8, 0x3f);     // multiplex ratio 64
    __cmd2(0xd3, 0x00);     // display offset 0
    __cmd2(0xd5, 0x80);     // clock divide ratio / oscillator frequency
    __cmd2(0xd9, 0x22);     // pre-charge period
    __cmd2(0xda, 0x12);     // COM pins configuration
    __cmd2(0xdb, 0x40);     // VCOMH deselect level
    __cmd(0xa1);            // segment remap
    __cmd(0xc8);            // COM scan direction
    sleep_ms(200);
    __cmd(0xaf);            // display on
    __cmd(0xa5);            // all pixels on
    sleep_ms(2000);
    __cmd(0xa4);            // show the RAM again

    info("DIAG 3 FILL: RAM all lit");
    __fill(1);
    sleep_ms(2000);
    info("DIAG 3   checkerboard of 8x8 squares");
    __fill(2);
    sleep_ms(3000);
    info("DIAG 3   RAM dark");
    __fill(0);
    sleep_ms(1000);

    info("DIAG 4 INVERT: checkerboard, inverse/normal 3 x at 1 s");
    __fill(2);
    for (int i = 0; i < 3; i++) {
        __cmd(0xa7);
        info("DIAG 4   inverse");
        sleep_ms(1000);
        __cmd(0xa6);
        info("DIAG 4   normal");
        sleep_ms(1000);
    }

    info("DIAG 5 CONTRAST: checkerboard at 0x01, 0x7f, 0xff for 2 s each");
    __cmd2(0x81, 0x01);
    info("DIAG 5   contrast 0x01");
    sleep_ms(2000);
    __cmd2(0x81, 0x7f);
    info("DIAG 5   contrast 0x7f");
    sleep_ms(2000);
    __cmd2(0x81, 0xff);
    info("DIAG 5   contrast 0xff");
    sleep_ms(2000);

    return CODE_SUCCESS;
}

#endif
