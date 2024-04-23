#ifdef T3_MOD_IO_LCD

#include "t3/io/lcd.h"
#include "t3/log.h"
#include "t3/time.h"

// https://github.com/stirback/LCDDriver/tree/master

#ifdef HAL_CAPS_GPIO



void __delay() {
    volatile int i;
    for(i = 0; i < 1500; i++);
    // sleep(1, TIME_PREC_US);
}

void __lcd_enable(lcd_t *self) {
    self->en->value.set(self->en, true);
}

void __lcd_disable(lcd_t *self) {
    self->en->value.set(self->en, false);
}

void __toggle_enable(lcd_t *self) {
    __lcd_enable(self);
    sleep(2, TIME_PREC_US);
    __lcd_disable(self);
    sleep(2, TIME_PREC_US);
    // __lcd_enable(self);
    // sleep(1, TIME_PREC_US);
    // __lcd_disable(self);
    // sleep(1, TIME_PREC_US);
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
    sleep(3, TIME_PREC_MS);
    __write_8bits(self, c);

    // bool bit;
    // uint8_t bit_pos;
    // __lcd_enable(self);
    // if (self->bitmode == LCD_BITMODE_4) {
    //     // for (int8_t i = 7; i >= 0; i--) {
    //     for (int8_t i = 0; i < 7; i++) {
    //         bit_pos = 1 << i;
    //         bit = (c & bit_pos) != 0;
    //         // debug("char[%c(%i)]: bit[%i]=%i", &c, c, i, bit);
    //         __set_pin(self->data_pins[i], bit);

    //         if (i == 4) {
    //             __lcd_enable(self);
    //             sleep(1, TIME_PREC_US);
    //             __delay();
    //             __lcd_disable(self);
    //             sleep(1, TIME_PREC_US);
    //         }
    //     }
    // } else {
    //     for (uint8_t i = 0; i < LCD_DATA_PIN_COUNT; i++) {
    //         bit_pos = 1 << i;
    //         bit = (c & bit_pos) != 0;
    //         debug("char[%c(%i)]: bit[%i]=%i", &c, c, i, bit);
    //         __set_pin(self->data_pins[i], bit);
    //     }
    // }
    // __lcd_enable(self);
    // sleep(1, TIME_PREC_US);
    // __delay();
    // __lcd_disable(self);
    // sleep(1, TIME_PREC_US);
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
            self->data_pins[i]->output_mode(self->data_pins[i], true, false);
        }
    }
}

void __lcd_read_mode(lcd_t *self) {
    if (self->rw != NULL) {
        self->rw->value.set(self->rw, true);

        for (int i = 0; i < 7; i++) {
            self->data_pins[i]->input_mode(self->data_pins[i], true, IO_PULL_FLOAT);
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

    // if (self->state.lines > 1) {
    //     if (addr > LCD_DDRAM_ADDR_MULTI_LINE1_END && addr < LCD_DDRAM_ADDR_LINE2_START) {
    //     } else if (addr > LCD_DDRAM_ADDR_LINE2_END) {
    //     }
    // } else {
    //     if (addr > LCD_DDRAM_ADDR_SINGLE_LINE1_END) {

    //     }
    // }

    // if (addr > LCD_DDRAM_ADDR_MAX) {
    //     raise_error_msgf("addr %x is outside the ddram address range of %x", addr, LCD_DDRAM_ADDR_MAX);
    // } else {
    //     debug("setting lcd ddram addr to %x", addr);
    //     __lcd_send_cmd(self, 0b10000000 | addr);
    // }

    debug("setting lcd ddram addr to %x", addr);
        __lcd_send_cmd(self, 0b10000000 | addr);
}

void __lcd_cgram_addr(lcd_t *self, uint8_t addr) {
    if (addr > LCD_CGRAM_ADDR_MAX) {
        raise_error_msgf("addr %x is outside the cgram address range of %x", addr, LCD_CGRAM_ADDR_MAX);
    } else {
        __lcd_send_cmd(self, 0b01000000 | addr);
    }
}

void __move_cursor(lcd_t *self) {
    if (self->state.cursor_pos < 0) {
        self->state.cursor_pos = 0;
    }
    if (self->state.cursor_pos >= LCD_STORE_LEN) {
        self->state.cursor_pos = LCD_STORE_LEN - 1;
    }
    if (self->state.cursor_pos > 39) {
        if (self->state.lines > 1) {
            __lcd_ddram_addr(self, LCD_LINE2_2_START + (self->state.cursor_pos - LCD_2LINE_ROW_LEN));
        } else {
            __lcd_ddram_addr(self, self->state.cursor_pos);
        }
    } else {
        __lcd_ddram_addr(self, self->state.cursor_pos);
    }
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

void lcd_move_cursor_to(lcd_t *self, unsigned char pos) {
    self->state.cursor_pos = pos;
    __move_cursor(self);
}

void lcd_move_cursor_by(lcd_t *self, unsigned char amt) {
    lcd_move_cursor_to(self, self->state.cursor_pos + amt);
}

void __lcd_append_char(lcd_t *self, char c) {
    __lcd_data_mode(self);
    __lcd_write_mode(self);
    __lcd_send_char(self, c);
    // self->state.cursor_pos++;
}

void __write_str(lcd_t *self, char *str) {
    char *tmp = str;
    while (tmp != 0 && *tmp != 0) {
        __lcd_append_char(self, *tmp++);
        self->state.cursor_pos++;
    }
}

void lcd_append(lcd_t *self, char *str) {
    strcpy(self->state.text + self->state.cursor_pos, str);
    __write_str(self, str);
}

void lcd_write(lcd_t *self, char *str) {
    debug("set led text to: %xs", str);
    lcd_clear(self);
    strcpy(self->state.text, str);
    __write_str(self, str);
}

void lcd_insert(lcd_t *self, char *text, uint8_t index, bool overwrite) {

}

// void lcd_write_line(lcd_t *self, char *str, uint8_t line) {
    
// }

// void lcd_write_char(lcd_t *self, char c) {

// }

void lcd_clear(lcd_t *self) {
    // debug("clearing lcd");
    memset(self->state.text, 0, LCD_STORE_LEN);
	__lcd_send_cmd(self, 0b00000001); 
    // __lcd_ddram_addr(self, 0x00);
    self->state.cursor_pos = 0;
    self->state.display_pos = 0;
}

void lcd_set_index(lcd_t *self, uint8_t index) {

}

// void lcd_set_cursor(lcd_t *self, uint8_t index) {
//     if (index > LCD_STORE_LEN) {
//         raise_error_msgf("cursor_pos index %i out of range", index);
//     } else {
//         self->state.cursor_pos = index;
//         __lcd_move_cursor_to(self);
//     }
// }

void lcd_shift_cursor(lcd_t *self, int8_t shift_amt) {
    if (shift_amt > 0) {
        for (int8_t i = 0; i < shift_amt; i++) {
            __lcd_send_cmd(self, 0b00010100);
            self->state.cursor_pos++;
        }
    } else {
        for (int8_t i = 0; i > shift_amt; i--) {
            __lcd_send_cmd(self, 0b00010000);
            self->state.cursor_pos--;
        }
    }
}

void lcd_shift_display(lcd_t *self, int8_t shift_amt) {
    if (shift_amt > 0) {
        for (unsigned char i = 0; i < shift_amt; i++) {
            if (self->state.display_pos < 16) {
                self->state.display_pos++;
                debug("scrolling display right to %i", self->state.display_pos);
                __lcd_send_cmd(self, 0b00011000);
            }
        }
    } else {
        for (signed char i = 0; i > shift_amt; i--) {
            if (self->state.display_pos > -16) {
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
}

void lcd_set_entry_mode(lcd_t *self, bool increment_address, bool shift_display) {
    __lcd_send_cmd(self, 0b00000100 | (increment_address << 1) | shift_display);
}

void lcd_set_display(lcd_t *self, bool display_on, bool cursor_on, bool cursor_blink) {
    self->state.display_on = display_on;
    self->state.cursor_blink = cursor_blink;
    self->state.cursor_on = cursor_on;
    __lcd_send_cmd(self, 0b00001000 | (display_on << 2) | (cursor_on << 1) | cursor_blink);
}

void lcd_set_function(lcd_t *self, bool bitmode_8, bool lines_2, bool font_5x11) {
    self->state.lines = lines_2 ? 2 : 1;
    self->state.font_5x11 = font_5x11;
    __lcd_send_cmd(self, 0b00100000 | (bitmode_8 << 4) | (lines_2 << 3) | (font_5x11 << 2));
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
    self->en = en->output_mode(en, true, false);
    self->rs = rs->output_mode(rs, false, false);
    self->rw = rw != NULL ? rw->output_mode(rw, false, false) : NULL;
    self->d4 = d4->output_mode(d4, true, false);
    self->d5 = d5->output_mode(d5, true, false);
    self->d6 = d6->output_mode(d6, true, false);
    self->d7 = d7->output_mode(d7, true, false);
    self->text.get = &__lcd_display_get_text;
    self->text.set = &lcd_write;
    self->bitmode = LCD_BITMODE_4;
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
    sleep(100, TIME_PREC_MS);
    __lcd_cmd_mode(self);
    __lcd_write_mode(self);
    sleep(100, TIME_PREC_US);
    __write_4bits(self, 0x30);
    sleep(5, TIME_PREC_MS);
    __write_4bits(self, 0x30);
    sleep(100, TIME_PREC_US);
    __write_4bits(self, 0x30);
    sleep(100, TIME_PREC_US);
    __write_4bits(self, 0x20);
    sleep(100, TIME_PREC_US);

    // lcd should now be in 4-bit mode
    lcd_set_function(self, false, true, false);
    sleep(50, TIME_PREC_US);
    lcd_set_display(self, false, false, false);
    sleep(50, TIME_PREC_US);
    lcd_set_entry_mode(self, true, false);
    sleep(50, TIME_PREC_US);
    lcd_set_display(self, true, true, true);
    lcd_clear(self);
    sleep(3, TIME_PREC_MS);
    lcd_home(self);
    sleep(3, TIME_PREC_MS);

    return self;
}

#endif

#endif