#include "t3/lcd.h"
#include "t3/log.h"

// https://github.com/stirback/LCDDriver/tree/master
void __toggle_enable(lcd_t *self) {
    lcd_disable(self);
    // volatile int i;
	// for(i = 0; i < 1500; i++);
    lcd_enable(self);
}

void __set_pin(io_pin_t *pin, bool value) {
        pin->value.set(pin, value);
}

void __lcd_print_char(lcd_t *self, char c) {
    bool bit;
    uint8_t dp;
    for (uint8_t i = 0; i < LCD_DATA_PIN_COUNT; i++) {
        dp = 1 << i;
        bit = (c & dp) != 0;
        __set_pin(self->data_pins[i], bit);

        if (i == 3 && self->bitmode == LCD_BITMODE_4) {
            __toggle_enable(self);
        }
    }
    __toggle_enable(self);
}

void lcd_print_string(lcd_t *self, char *str) {
    lcd_clear(self);
    char *tmp = str;
    while (tmp != 0 && *tmp != 0) {
        lcd_print_char(self, *tmp++);
    }
}

void lcd_print_char(lcd_t *self, char c) {
    lcd_data_mode(self);
    lcd_write_mode(self);
    lcd_enable(self);
    __lcd_print_char(self, c);
    self->state.cursor++;
}

void lcd_cmd_mode(lcd_t *self) {
    self->rs->value.set(self->rs, false);
}

void lcd_data_mode(lcd_t *self) {
    self->rs->value.set(self->rs, true);
}

void lcd_write_mode(lcd_t *self) {
    if (self->rw != NULL) {
        self->rw->value.set(self->rw, false);
    }
}

void lcd_enable(lcd_t *self) {
    if (self->en != NULL) {
        self->en->value.set(self->en, true);
    }
}

void lcd_disable(lcd_t *self) {
    if (self->en != NULL) {
        self->en->value.set(self->en, false);
    }
}

void lcd_send_cmd(lcd_t *self, char cmd) {
    lcd_cmd_mode(self);
    lcd_write_mode(self);
    lcd_enable(self);
    __lcd_print_char(self, cmd);
}

void lcd_clear(lcd_t *self){
	lcd_send_cmd(self, 0b00000001); //Clear
    self->state.cursor = 0;
}

void lcd_second_line(lcd_t *self) {
	lcd_send_cmd(self, 0b11000000); //Second Line
}

void lcd_reset_cursor(lcd_t *self) {
	lcd_send_cmd(self, 0b00000010); //Set 
}

void lcd_cursor_right(lcd_t *self) {
	lcd_send_cmd(self, 0x14); //Move Right 
}

void lcd_cursor_left(lcd_t *self) {
	lcd_send_cmd(self, 0b00010000); //Move left
}

void lcd_display_right(lcd_t *self) {
	lcd_send_cmd(self, 0b00011100); //Move Display Right
}

void lcd_display_left(lcd_t *self) {
	lcd_send_cmd(self, 0b00011000); //Move Display Left
}

char *__lcd_display_get_text(lcd_t *self) {
    return self->state.text;
}

void __lcd_ddram_addr(lcd_t *self, uint8_t addr) {
    if (addr > LCD_DDRAM_ADDR_MAX) {
        raise_error_msgf("addr %x is outside the ddram address range of %x", addr, LCD_DDRAM_ADDR_MAX);
    } else {
        lcd_send_cmd(self, 0b10000000 | addr);
    }
}

void __lcd_cgram_addr(lcd_t *self, uint8_t addr) {
    if (addr > LCD_CGRAM_ADDR_MAX) {
        raise_error_msgf("addr %x is outside the cgram address range of %x", addr, LCD_CGRAM_ADDR_MAX);
    } else {
        lcd_send_cmd(self, 0b01000000 | addr);
    }
}

void __lcd_move_cursor(lcd_t *self) {
    if (self->state.cursor > 39) {
        if (self->state.lines > 1) {
            __lcd_ddram_addr(self, LCD_LINE2_2_START + (self->state.cursor - LCD_2LINE_ROW_LEN));
        } else {
            __lcd_ddram_addr(self, self->state.cursor);
        }
    } else {
        __lcd_ddram_addr(self, self->state.cursor);
    }
}

void lcd_set_cursor(lcd_t *self, uint8_t index) {
    if (index > LCD_STORE_LEN) {
        raise_error_msgf("cursor index %i out of range", index);
    } else {
        self->state.cursor = index;
        __lcd_move_cursor(self);
    }
}

void lcd_shift_cursor(lcd_t *self, int8_t shift_amt) {
    if (shift_amt > 0) {
        for (uint8_t i = 0; i < shift_amt; i++) {
            lcd_send_cmd(self, 0b00010100);
            self->state.cursor++;
        }
    } else {
        for (uint8_t i = 0; i > shift_amt; i--) {
            lcd_send_cmd(self, 0b00010000);
            self->state.cursor--;
        }
    }
}

void lcd_scroll_display(lcd_t *self, int8_t scroll_amt) {
    if (scroll_amt > 0) {
        for (uint8_t i = 0; i < scroll_amt; i++) {
            lcd_send_cmd(self, 0b00011000);
        }
    } else {
        for (uint8_t i = 0; i > scroll_amt; i--) {
            lcd_send_cmd(self, 0b00011100);
        }
    }
}

void lcd_home(lcd_t *self) {
    lcd_send_cmd(self, 0b00000010);
    self->state.cursor = 0;
}

void lcd_set_entry_mode(lcd_t *self, bool shift_display, bool shift_right) {
    lcd_send_cmd(self, 0b00000100 | (shift_right << 1) | shift_display);
}

void lcd_set_display(lcd_t *self, bool display_on, bool cursor_on, bool cursor_blink) {
    self->state.display_on = display_on;
    self->state.cursor_blink = cursor_blink;
    self->state.cursor_on = cursor_on;
    lcd_send_cmd(self, 0b00001000 | (display_on << 2) | (cursor_on << 1) | cursor_blink);
}

void lcd_setup(lcd_t *self, bool bitmode_8, bool lines_2, bool font_5x11) {
    self->state.lines = lines_2 ? 2 : 1;
    self->state.font_5x11 = font_5x11;
    lcd_send_cmd(self, 0b00100000 | (bitmode_8 << 4) | (lines_2 << 3) | (font_5x11 << 2));
}



// TODO: implement read functions/commands

lcd_t *lcd_init_8pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d0, io_pin_t *d1, io_pin_t *d2, io_pin_t *d3, 
    io_pin_t *d4, io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only) {
    // TODO: implement
    self->write_only = write_only;
    lcd_send_cmd(self, 0b00111000); //Function Set
    lcd_clear(self); // TODO: typo?
    lcd_send_cmd(self, 0b00000110); //Increment and shift cursor
    lcd_send_cmd(self, 0b00001110); //Turn on display
    lcd_clear(self);
}

lcd_t *lcd_init_4pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d4, 
    io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only) {
    // self->state.display_on = true;
    // self->state.cursor = 0;
    // self->state.cursor_blink = false;
    // self->state.cursor_on = false;
    // self->state.lines = 2;

    self->write_only = write_only;
    self->en = en;
    self->rs = rs;
    self->rw = rw;
    self->d4 = d4;
    self->d5 = d5;
    self->d6 = d6;
    self->d7 = d7;
    self->text.get = &__lcd_display_get_text;
    self->text.set = &lcd_print_string;
    self->bitmode = LCD_BITMODE_4;
    
    self->data_pins[0] = self->d4;
    self->data_pins[1] = self->d5;
    self->data_pins[2] = self->d6;
    self->data_pins[3] = self->d7;
    self->data_pins[4] = self->d4;
    self->data_pins[5] = self->d5;
    self->data_pins[6] = self->d6;
    self->data_pins[7] = self->d7;

    debug("sending lcd init commands");
    lcd_setup(self, false, true, false);
    lcd_set_entry_mode(self, true, false);
    lcd_set_display(self, true, true, true);
    lcd_clear(self);
    // lcd_send_cmd(self, 0b00101000); //Function Set
    // lcd_send_cmd(self, 0b00000110); //Increment and shift cursor
    // lcd_send_cmd(self, 0b00001110); //Turn on display
    return self;
}