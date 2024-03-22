#pragma once

// https://github.com/stirback/LCDDriver/tree/master

#include "t3/core.h"
#include "t3/io.h"

#define LCD_DATA_PIN_COUNT 8

typedef enum {
    LCD_BITMODE_4 = 4,
    LCD_BITMODE_8 = 8,
} lcd_bitmodes_t;

typedef struct {
    output_pin_t *en;
    output_pin_t *rs;
    output_pin_t *rw;
    output_pin_t *d4;
    output_pin_t *d5;
    output_pin_t *d6;
    output_pin_t *d7;
    char *text;
    lcd_bitmodes_t bitmode;
    output_pin_t *data_pins[LCD_DATA_PIN_COUNT];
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
lcd_t *lcd_init_8pin(lcd_t *self, output_pin_t *en, output_pin_t *rw, output_pin_t *rs, output_pin_t *d4, output_pin_t *d5, output_pin_t *d6, output_pin_t *d7);
lcd_t *lcd_init_4pin(lcd_t *self, output_pin_t *en, output_pin_t *rw, output_pin_t *rs, output_pin_t *d4, output_pin_t *d5, output_pin_t *d6, output_pin_t *d7);