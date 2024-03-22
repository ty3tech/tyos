#include "t3/lcd.h"

// https://github.com/stirback/LCDDriver/tree/master


void lcd_print_char(lcd_t *self, char c) {
    for (uint8_t i = 0; i < LCD_DATA_PIN_COUNT; i++) {
        uint8_t dp = 1 << i;
        bool bit = ((c & dp) != 0);
        output_pin_set_value(self->data_pins[i % self->bitmode], bit);

        if (i > 3 && self->bitmode == LCD_BITMODE_4) {
            lcd_disable(self);
            sleep_us(1500);
            lcd_enable(self);
        }
    }
    sleep_us(1500);
}

void lcd_print_string(lcd_t *self, char *str) {
    char *tmp = str;
    while (tmp != 0) {
        lcd_print_char(self, *tmp++);
    }
}

void lcd_cmd_mode(lcd_t *self) {
    output_pin_set_value(self->rs, true);
}

void lcd_data_mode(lcd_t *self) {
    output_pin_set_value(self->rs, false);
}

void lcd_write_mode(lcd_t *self) {
    if (self->rw != NULL) {
        output_pin_set_value(self->rw, false);
    }
}

void lcd_enable(lcd_t *self) {
    if (self->en != NULL) {
        output_pin_set_value(self->en, true);
    }
}

void lcd_disable(lcd_t *self) {
    if (self->en != NULL) {
        output_pin_set_value(self->en, false);
    }
}

void lcd_send_cmd(lcd_t *self, char cmd) {
    lcd_cmd_mode(self);
    lcd_write_mode(self);
    lcd_enable(self);
    lcd_print_char(self, cmd);
}

void lcd_clear(lcd_t *self){
	lcd_send_cmd(self, 0b00000001); //Clear
}

void lcd_second_line(lcd_t *self){
	lcd_send_cmd(self, 0b11000000); //Second Line
}

void lcd_reset_cursor(lcd_t *self){
	lcd_send_cmd(self, 0b00000010); //Set 
}

void lcd_cursor_right(lcd_t *self){
	lcd_send_cmd(self, 0x14); //Move Right 
}

void lcd_cursor_left(lcd_t *self){
	lcd_send_cmd(self, 0b00010000); //Move left
}

void lcd_display_right(lcd_t *self){
	lcd_send_cmd(self, 0b00011100); //Move Display Right
}

void lcd_display_left(lcd_t *self){
	lcd_send_cmd(self, 0b00011000); //Move Display Left
}

lcd_t *lcd_init_8pin(lcd_t *self, output_pin_t *en, output_pin_t *rw, output_pin_t *rs, output_pin_t *d4, output_pin_t *d5, output_pin_t *d6, output_pin_t *d7) {

    lcd_send_cmd(self, 0b00111000); //Function Set
    lcd_clear(self); // TODO: typo?
    lcd_send_cmd(self, 0b00000110); //Increment and shift cursor
    lcd_send_cmd(self, 0b00001110); //Turn on display
    lcd_clear(self);
}

lcd_t *lcd_init_4pin(lcd_t *self, output_pin_t *en, output_pin_t *rw, output_pin_t *rs, output_pin_t *d4, output_pin_t *d5, output_pin_t *d6, output_pin_t *d7) {
    self->en = en;
    self->rs = rs;
    self->rw = rw;
    self->d4 = d4;
    self->d5 = d5;
    self->d6 = d6;
    self->d7 = d7;
    self->text = NULL;
    self->bitmode = LCD_BITMODE_4;
    
    self->data_pins[0] = self->d4;
    self->data_pins[1] = self->d5;
    self->data_pins[2] = self->d6;
    self->data_pins[3] = self->d7;
    self->data_pins[4] = self->d4;
    self->data_pins[5] = self->d5;
    self->data_pins[6] = self->d6;
    self->data_pins[7] = self->d7;

    lcd_send_cmd(self, 0b00101000); //Function Set
    lcd_send_cmd(self, 0b00000110); //Turn on display
    lcd_send_cmd(self, 0b00001110); //Increment and shift cursor
    lcd_clear(self);
    return self;
}