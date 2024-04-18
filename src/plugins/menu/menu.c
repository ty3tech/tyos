#include "t3/modules/menu/module.h"
#include <t3/io/sn74595.h>

uint32_t i = 0;
lcd_t *lcd;
board_t *board;
char buf[100];
bool clear = false;;

void __menu_rotate(void *sender, void *args) {
    rot_ctrl_t *rot = (rot_ctrl_t*)sender;
    debug("menu rotated %i", rot->dir);
    lcd_shift_cursor(lcd, rot->dir);
}

void __menu_press(void *sender, void *args) {
    debug("menu pressed");
    if (clear) {
        lcd_clear(lcd);
    } else {
        lcd_write(lcd, "testing123");
    }
}

void __menu_release(void *sender, void *args) {
    debug("menu released");
}

void menu_init(module_t *mod, sys_t *sys) {
    debug("initializing menu");
    
    debug("creating shift_reg2");
    board = sys->board;
    sn74595_t *sr = sn74595_create(board_get_pin(board, 13), 
        board_get_pin(board, 14), board_get_pin(board, 15), NULL, NULL, 1);
    sr->bit_order = BIT_ORDER_MSB;

    
    debug("initializing lcd");

    lcd_init_4pin(&mod_inst.lcd, 
        sn74595_get_pin(&mod_inst.sr, 0, true), //en 
        NULL, //rw
        sn74595_get_pin(&mod_inst.sr, 1, true), //rs
        sn74595_get_pin(&mod_inst.sr, 2, true), //d4
        sn74595_get_pin(&mod_inst.sr, 3, true), //d5
        sn74595_get_pin(&mod_inst.sr, 4, true), //d6
        sn74595_get_pin(&mod_inst.sr, 5, true), //d7
        true); 
    
    // lcd_init_4pin(&mod_inst.lcd, 
    //     &app.board.base.gp9, //en
    //     NULL, //rw
    //     &app.board.base.gp12, //rs
    //     &app.board.base.gp14, //d4
    //     &app.board.base.gp15, //d5
    //     &app.board.base.gp27, //d6
    //     &app.board.base.gp28, //d7
    //     true); 

    lcd = &mod_inst.lcd;
    // lcd_set_display(lcd, true, true, true);
    // lcd_set_entry_mode(lcd, false, false);
    // lcd_setup(lcd, false, true, false);
    lcd->text.set(lcd, "loading...");

    event_subscribe(&mod_inst.rot.on_rotate, &__menu_rotate);
    event_subscribe(&mod_inst.rot.sw.on_pressed, &__menu_press);
    event_subscribe(&mod_inst.rot.sw.on_released, &__menu_release);
}

void menu_update(module_t *mod) {
    debug("updating menu");
    ctrl_mgr_update(&mod->sys->clk);
}