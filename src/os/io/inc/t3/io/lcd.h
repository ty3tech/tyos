
#pragma once

// https://github.com/stirback/LCDDriver/tree/master

#include "t3/core.h"
#include "t3/io/pins.h"

// TODO: move into ic/displays/...

#if OS_CAPS(IO_LCD)

#define LCD_DATA_PIN_COUNT 8
#define LCD_DDRAM_ADDR_MIN 0x00
#define LCD_DDRAM_ADDR_MAX 0x4F
#define LCD_DDRAM_ADDR_LINE1_START 0x00
#define LCD_DDRAM_ADDR_SINGLE_LINE1_END 0x4f
#define LCD_DDRAM_ADDR_MULTI_LINE1_END 0x27
#define LCD_DDRAM_ADDR_LINE2_START 0x40
#define LCD_DDRAM_ADDR_LINE2_END 0x67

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

typedef unsigned char lcd_pos_t;
typedef enum {
    LCD_BITMODE_4 = 4,
    LCD_BITMODE_8 = 8,
} lcd_bitmodes_t;

typedef struct {
    bool display_on;
    bool shift_display;
    bool shift_right;
    bool font_5x11;
    signed char cursor_pos;
    signed char display_pos;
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
    bool auto_scroll;
} lcd_t;

#if HAL_CAPS(GPIO)
lcd_t *lcd_init_8pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d0, io_pin_t *d1, io_pin_t *d2, io_pin_t *d3, 
    io_pin_t *d4, io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only);
lcd_t *lcd_init_4pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d4, 
    io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only);
void lcd_set_function(lcd_t *self, bool bitmode_8, bool lines_2, bool font_5x11);
void lcd_set_display(lcd_t *self, bool display_on, bool cursor_on, bool cursor_blink);
void lcd_set_entry_mode(lcd_t *self, bool shift_display, bool shift_right);
void lcd_home(lcd_t *self);
void lcd_shift_display(lcd_t *self, int8_t shift_amt);
void lcd_clear_line(lcd_t *self, char line);
void lcd_clear(lcd_t *self);
void lcd_write(lcd_t *self, char *str);
void lcd_writeline(lcd_t *self, char line, char *str);
void lcd_append(lcd_t *self, char *str);
void lcd_insert(lcd_t *self, unsigned char row, unsigned char col, char *str, bool overwrite);
void lcd_move_cursor_to(lcd_t *self, unsigned char pos);
void lcd_move_cursor_by(lcd_t *self, unsigned char amt);
void lcd_move_cursor_row_col(lcd_t *self, unsigned char row, unsigned char col);
#endif

#endif