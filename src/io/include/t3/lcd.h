#pragma once

// https://github.com/stirback/LCDDriver/tree/master

#include "t3/core.h"
#include "t3/io.h"

#define LCD_DATA_PIN_COUNT 8
#define LCD_DDRAM_ADDR_MIN 0x00
#define LCD_DDRAM_ADDR_MAX 0x4F

#define LCD_CGRAM_ADDR_MIN 0x00
#define LCD_CGRAM_ADDR_MAX 0x0F

#define LCD_LINE1_1_START 0x00
#define LCD_LINE1_1_END 0x47
#define LCD_LINE1_2_START 0x00
#define LCD_LINE1_2_END 0x27
#define LCD_LINE2_2_START 0x40
#define LCD_LINE2_2_END 0x67
#define LCD_STORE_LEN 80
#define LCD_DISPLAY_LEN 16
#define LCD_2LINE_ROW_LEN 40

typedef enum {
    LCD_BITMODE_4 = 4,
    LCD_BITMODE_8 = 8,
} lcd_bitmodes_t;

typedef struct {
    bool display_on;
    bool shift_display;
    bool shift_right;
    bool font_5x11;
    uint8_t cursor;
    char text[LCD_STORE_LEN];
    uint8_t lines;
    bool cursor_on;
    bool cursor_blink;
} lcd_state_t;

typedef struct __lcd {
    lcd_state_t state;
    io_pin_t *en;
    io_pin_t *rs;
    io_pin_t *rw;
    io_pin_t *d4;
    io_pin_t *d5;
    io_pin_t *d6;
    io_pin_t *d7;
    bool write_only;
    prop(char*, __lcd, text);
    lcd_bitmodes_t bitmode;
    io_pin_t *data_pins[LCD_DATA_PIN_COUNT];
} lcd_t;


void lcd_print_char(lcd_t *self, char c);
void lcd_print_string(lcd_t *self, char *str);
void lcd_cmd_mode(lcd_t *self);
void lcd_data_mode(lcd_t *self);
void lcd_write_mode(lcd_t *self);
void lcd_enable(lcd_t *self);
void lcd_disable(lcd_t *self);
void lcd_send_cmd(lcd_t *self, char cmd);
void lcd_clear(lcd_t *self);
void lcd_second_line(lcd_t *self);
void lcd_reset_cursor(lcd_t *self);
void lcd_cursor_right(lcd_t *self);
void lcd_cursor_left(lcd_t *self);
void lcd_display_right(lcd_t *self);
void lcd_display_left(lcd_t *self);
lcd_t *lcd_init_8pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d0, io_pin_t *d1, io_pin_t *d2, io_pin_t *d3, 
    io_pin_t *d4, io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only);
lcd_t *lcd_init_4pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d4, 
    io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only);