
#include "t3/io/lcd.h"
#include "t3/core/log.h"
#include "t3/core/time.h"


// TODO: move into ic/displays/...

#if HAL_CAPS(GPIO)
#if OS_CAPS(IO_LCD)

// https://github.com/stirback/LCDDriver/tree/master




void __delay() {
    volatile int i;
    for(i = 0; i < 1500; i++);
    // sleep_time(1, TIME_PREC_US);
}

void __lcd_enable(lcd_t *self) {
    self->en->value.set(self->en, true);
}

void __lcd_disable(lcd_t *self) {
    self->en->value.set(self->en, false);
}

void __toggle_enable(lcd_t *self) {
    __lcd_enable(self);
    sleep_time(2, TIME_PREC_US);
    __lcd_disable(self);
    sleep_time(2, TIME_PREC_US);
    // __lcd_enable(self);
    // sleep_time(1, TIME_PREC_US);
    // __lcd_disable(self);
    // sleep_time(1, TIME_PREC_US);
}

void __set_pin(io_pin_t *pin, bool value) {
    pin->value.set(pin, value);
}

void __write_4bits(lcd_t *self, char c) {
    bool bit;
    uint8_t bit_pos;
    // debug("writing 4bits %s", bin(c, 4));
    for (int8_t i = 0; i < 4; i++) {
        bit_pos = 1 << i;
        bit = (c & bit_pos) != 0;
        // debug("char[%c(%i)]: bit[%i]=%i", &c, c, i, bit);
        __set_pin(self->data_pins[i], bit);
    }
    __toggle_enable(self);
}

void __write_8bits(lcd_t *self, char c) {
    // debug("writing 8bits %s", bin8(c));
    __write_4bits(self, c >> 4);
    __write_4bits(self, c);
}

void __lcd_send_char(lcd_t *self, char c) {
    __lcd_disable(self);
    sleep_time(3, TIME_PREC_MS);
    __write_8bits(self, c);
}

void __lcd_cmd_mode(lcd_t *self) {
    self->rs->value.set(self->rs, false);
}

void __lcd_data_mode(lcd_t *self) {
    self->rs->value.set(self->rs, true);
}

void __lcd_write_mode(lcd_t *self) {
    if (self->rw != NULL) {
        self->rw->value.set(self->rw, false);

        for (int i = 0; i < 7; i++) {
            io_pin_config_out(self->data_pins[i], IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
        }
    }
}

void __lcd_read_mode(lcd_t *self) {
    if (self->rw != NULL) {
        self->rw->value.set(self->rw, true);

        for (int i = 0; i < 7; i++) {
            io_pin_config_in(self->data_pins[i], IO_PIN_FUNC_GPIO, IO_PULL_FLOAT, false);
        }
    }
}

void __lcd_send_cmd(lcd_t *self, char cmd) {
    // debug("cmd: %s", bin8(cmd));
    __lcd_cmd_mode(self);
    __lcd_write_mode(self);
    // __lcd_disable(self);
    // __delay();
    __lcd_send_char(self, cmd);
}

char *__lcd_display_get_text(lcd_t *self) {
    return self->state.text;
}



void __lcd_ddram_addr(lcd_t *self, unsigned char addr) {
    if ((self->state.lines > 1 && 
        ((addr > LCD_DDRAM_ADDR_MULTI_LINE1_END && addr < LCD_DDRAM_ADDR_LINE2_START) || 
        addr > LCD_DDRAM_ADDR_LINE2_END)) ||
        (self->state.lines < 1 && addr > LCD_DDRAM_ADDR_SINGLE_LINE1_END)) {
            raise_error_msgf("invalid ddram address: %x", addr);
            return;
        }

    // debug("setting lcd ddram addr to %x", addr);
    __lcd_send_cmd(self, 0b10000000 | addr);
}

void __lcd_cgram_addr(lcd_t *self, uint8_t addr) {
    if (addr > LCD_CGRAM_ADDR_MAX) {
        raise_error_msgf("addr %x is outside the cgram address range of %x", addr, LCD_CGRAM_ADDR_MAX);
    } else {
        __lcd_send_cmd(self, 0b01000000 | addr);
    }
}

void __on_cursor_moved(lcd_t *self) {
    char pos;
    if (self->state.lines > 1) {
        pos = self->state.cursor_pos % LCD_2LINE_ROW_LEN;
    } else {
        pos = self->state.cursor_pos;
    }

    while (pos >= (self->state.display_pos + LCD_DISPLAY_LEN)) {
        lcd_shift_display(self, 1);
    }
    while (pos < self->state.display_pos) {
        lcd_shift_display(self, -1);
    }
}

void __move_cursor(lcd_t *self) {
    if (self->state.cursor_pos < 0) {
        self->state.cursor_pos = LCD_STORE_LEN - 1;
    }
    if (self->state.cursor_pos >= LCD_STORE_LEN) {
        self->state.cursor_pos = 0;
    }
    if (self->state.cursor_pos >= LCD_2LINE_ROW_LEN) {
        if (self->state.lines > 1) {
            __lcd_ddram_addr(self, LCD_LINE2_2_START + (self->state.cursor_pos - LCD_2LINE_ROW_LEN));
        } else {
            __lcd_ddram_addr(self, self->state.cursor_pos);
        }
    } else {
        __lcd_ddram_addr(self, self->state.cursor_pos);
    }

    __on_cursor_moved(self);
}

bool is_busy(lcd_t *self) {
    if (self->rw != NULL) {
        __lcd_read_mode(self);
        // TODO: implement
        return false;
    } else {
        return false;
    }
}

void lcd_move_cursor_to(lcd_t *self, lcd_pos_t pos) {
    self->state.cursor_pos = pos;
    __move_cursor(self);
}

void lcd_move_cursor_by(lcd_t *self, lcd_pos_t amt) {
    lcd_move_cursor_to(self, self->state.cursor_pos + amt);
}

void lcd_move_cursor_row_col(lcd_t *self, lcd_pos_t row, lcd_pos_t col) {
    lcd_move_cursor_to(self, (row * LCD_2LINE_ROW_LEN) + col);
}

void __lcd_put_char(lcd_t *self, char c) {
    __lcd_data_mode(self);
    __lcd_write_mode(self);
    __lcd_send_char(self, c);
    // self->state.cursor_pos++;
}

void __write_str(lcd_t *self, char *str) {
    // debug("write lcd text: %s", str);

    char *tmp = str;
    char len = 0;
    while (tmp != 0 && *tmp != 0) {
        // TODO: this prevents the last char from being written, need to ensure cursor gets wrapped properly
        __lcd_put_char(self, *tmp++);
        len++;

        if (self->state.cursor_pos >= (LCD_STORE_LEN - 1)) {
            if (tmp != 0 && *tmp != 0) {
                raise_error_msgf("text truncated due to cursor pos %i out of bounds", self->state.cursor_pos + 1);
            } else {
                info("cursor pos %i is at the end of bounds", self->state.cursor_pos);
            }
            self->state.cursor_pos = 0;
            break;
        } else {
            self->state.cursor_pos++;
        }
    }

    __on_cursor_moved(self);

    // debug("wrote %i chars, lcd cursor pos: %i", len, self->state.cursor_pos);
}

void lcd_append(lcd_t *self, char *str) {
    size_t len = strlen(str);
    if ((self->state.cursor_pos + len) > LCD_STORE_LEN) {
        raise_error_msgf("string is too long to append: %i + %i > %i", self->state.cursor_pos, len, LCD_STORE_LEN);
        warn("string: '%s' truncated to %i chars", str, LCD_STORE_LEN - self->state.cursor_pos);
        strncpy(self->state.text + self->state.cursor_pos, str, LCD_STORE_LEN - self->state.cursor_pos);
    } else {
        strcpy(self->state.text + self->state.cursor_pos, str);
    }
    __write_str(self, str);
}

void lcd_write(lcd_t *self, char *str) {
    size_t len = strlen(str);
    if (len > LCD_STORE_LEN) {
        raise_error_msgf("string is too long: %i > %i", len, LCD_STORE_LEN);
        strncpy(self->state.text, str, LCD_STORE_LEN);
    } else {
        strcpy(self->state.text, str);
    }

    lcd_clear(self);
    __write_str(self, str);
}

void lcd_writeline(lcd_t *self, char line, char *str) {
    if (line >= self->state.lines) {
        raise_error_msgf("invalid line: %i", line);
    } else {
        lcd_move_cursor_row_col(self, line, 0);
        // TODO: need to clear the rest of the line
        lcd_append(self, str);
    }
}

void lcd_insert(lcd_t *self, unsigned char row, unsigned char col, char *str, bool overwrite) {
    lcd_move_cursor_row_col(self, row, col);
    if (overwrite) {
        lcd_append(self, str);
    } else {
        int remain = (LCD_STORE_LEN - self->state.cursor_pos) - strlen(str);
        if (remain > 0) {
            // strlcpy(self->state.text[self->state.cursor_pos] + remain, self->state.text[self->state.cursor_pos], remain);
            str = strncat(str, self->state.text + self->state.cursor_pos, remain);
        }
        // strncat(str, self->state.text[self->state.cursor_pos], remain);
        lcd_append(self, str);
    }
}

void lcd_clear_line(lcd_t *self, char line) {
    if (line > self->state.lines) {
        raise_error_msgf("invalid line: %i", line);
    } else {
        memset(self->state.text + (line * LCD_2LINE_ROW_LEN), 0, LCD_2LINE_ROW_LEN);
        lcd_move_cursor_row_col(self, line, 0);
        for (char i = 0; i < LCD_2LINE_ROW_LEN; i++) {
            __lcd_put_char(self, 0);
        }
    }
}

void lcd_clear(lcd_t *self) {
    // debug("clearing lcd");
    memset(self->state.text, 0, LCD_STORE_LEN);
	__lcd_send_cmd(self, 0b00000001); 
    // __lcd_ddram_addr(self, 0x00);
    self->state.cursor_pos = 0;
    self->state.display_pos = 0;
    sleep_time(3, TIME_PREC_MS);
}

void lcd_shift_display(lcd_t *self, int8_t shift_amt) {
    if (shift_amt > 0) {
        for (unsigned char i = 0; i < shift_amt; i++) {
            if (self->state.display_pos < 24) {
                self->state.display_pos++;
                debug("scrolling display right to %i", self->state.display_pos);
                __lcd_send_cmd(self, 0b00011000);
            }
        }
    } else {
        for (signed char i = 0; i > shift_amt; i--) {
            if (self->state.display_pos > 0) {
                self->state.display_pos--;
                debug("scrolling display left to %i", self->state.display_pos);
                __lcd_send_cmd(self, 0b00011100);
            }
        }
    }
}

void lcd_home(lcd_t *self) {
    __lcd_send_cmd(self, 0b00000010);
    self->state.cursor_pos = 0;
    sleep_time(3, TIME_PREC_MS);
}

void lcd_set_entry_mode(lcd_t *self, bool increment_address, bool shift_display) {
    __lcd_send_cmd(self, 0b00000100 | (increment_address << 1) | shift_display);
    sleep_time(50, TIME_PREC_US);
}

void lcd_set_display(lcd_t *self, bool display_on, bool cursor_on, bool cursor_blink) {
    self->state.display_on = display_on;
    self->state.cursor_blink = cursor_blink;
    self->state.cursor_on = cursor_on;
    __lcd_send_cmd(self, 0b00001000 | (display_on << 2) | (cursor_on << 1) | cursor_blink);
    sleep_time(50, TIME_PREC_US);
}

void lcd_set_function(lcd_t *self, bool bitmode_8, bool lines_2, bool font_5x11) {
    self->state.lines = lines_2 ? 2 : 1;
    self->state.font_5x11 = font_5x11;
    __lcd_send_cmd(self, 0b00100000 | (bitmode_8 << 4) | (lines_2 << 3) | (font_5x11 << 2));
    sleep_time(50, TIME_PREC_US);
}

// TODO: implement read functions/commands

lcd_t *lcd_init_8pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d0, io_pin_t *d1, io_pin_t *d2, io_pin_t *d3, 
    io_pin_t *d4, io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only) {
    // TODO: implement
    self->write_only = write_only;
    __lcd_send_cmd(self, 0b00111000); //Function Set
    lcd_clear(self); // TODO: typo?
    __lcd_send_cmd(self, 0b00000110); //Increment and shift cursor_pos
    __lcd_send_cmd(self, 0b00001110); //Turn on display
    lcd_clear(self);

    return self;
}

lcd_t *lcd_init_4pin(lcd_t *self, io_pin_t *en, io_pin_t *rw, io_pin_t *rs, io_pin_t *d4, 
    io_pin_t *d5, io_pin_t *d6, io_pin_t *d7, bool write_only) {
    self->write_only = write_only;
    self->en = io_pin_config_out(en, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    self->rs = io_pin_config_out(rs, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false);
    self->rw = rw != NULL ? io_pin_config_out(rw, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, false, false) : NULL;

    self->d4 = io_pin_config_out(d4, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    self->d5 = io_pin_config_out(d5, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    self->d6 = io_pin_config_out(d6, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    self->d7 = io_pin_config_out(d7, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    self->text.get = &__lcd_display_get_text;
    self->text.set = &lcd_write;
    self->bitmode = LCD_BITMODE_4;
    self->auto_scroll = true;
    self->state.cursor_pos = 0;
    self->state.display_pos = 0;
    
    self->data_pins[0] = self->d4;
    self->data_pins[1] = self->d5;
    self->data_pins[2] = self->d6;
    self->data_pins[3] = self->d7;
    self->data_pins[4] = self->d4;
    self->data_pins[5] = self->d5;
    self->data_pins[6] = self->d6;
    self->data_pins[7] = self->d7;

    // init display
    // requires special sequence after power-on, best documented here:
    // https://web.alfredstate.edu/faculty/weimandn/lcd/lcd_initialization/lcd_initialization_index.html
    sleep_time(100, TIME_PREC_MS);
    __lcd_cmd_mode(self);
    __lcd_write_mode(self);
    sleep_time(100, TIME_PREC_US);
    __write_4bits(self, 0x30);
    sleep_time(5, TIME_PREC_MS);
    __write_4bits(self, 0x30);
    sleep_time(100, TIME_PREC_US);
    __write_4bits(self, 0x30);
    sleep_time(100, TIME_PREC_US);
    __write_4bits(self, 0x20);
    sleep_time(100, TIME_PREC_US);

    // lcd should now be in 4-bit mode
    lcd_set_function(self, false, true, false);
    // sleep_time(50, TIME_PREC_US);
    lcd_set_display(self, false, false, false);
    // sleep_time(50, TIME_PREC_US);
    lcd_set_entry_mode(self, true, false);
    // sleep_time(50, TIME_PREC_US);
    lcd_set_display(self, true, true, true);
    // sleep_time(50, TIME_PREC_US);
    lcd_clear(self);
    // sleep_time(3, TIME_PREC_MS);
    lcd_home(self);
    // sleep_time(3, TIME_PREC_MS);

    return self;
}

#endif

#endif