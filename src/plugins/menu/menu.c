#include "t3/modules/menu/module.h"
#include "t3/sys/os.h"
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
    
    debug("creating shift_reg");
    board = sys->board;
    sn74595_t *sr = sn74595_init(
        &mod_inst.sr, 
        board_get_pin(board, 13), 
        board_get_pin(board, 15), 
        board_get_pin(board, 14), NULL, NULL, 1);
    sr->bit_order = BIT_ORDER_MSB;

    
    debug("initializing lcd");

    // lcd_init_4pin(&mod_inst.lcd, 
    //     sn74595_get_pin(&mod_inst.sr, 0, true), //en 
    //     NULL, //rw
    //     sn74595_get_pin(&mod_inst.sr, 1, true), //rs
    //     sn74595_get_pin(&mod_inst.sr, 2, true), //d4
    //     sn74595_get_pin(&mod_inst.sr, 3, true), //d5
    //     sn74595_get_pin(&mod_inst.sr, 4, true), //d6
    //     sn74595_get_pin(&mod_inst.sr, 5, true), //d7
    //     true); 
    
    lcd_init_4pin(&mod_inst.lcd, 
        board_get_pin(board, 16), //en
        NULL,
        // board_get_pin(board, 18), //rw
        board_get_pin(board, 17), //rs
        board_get_pin(board, 12), //d4
        board_get_pin(board, 13), //d5
        board_get_pin(board, 14), //d6
        board_get_pin(board, 15), //d7
        true); 
    
    sleep(5, TIME_PREC_S);

    lcd = &mod_inst.lcd;
    // lcd_set_display(lcd, true, true, true);
    // lcd_set_entry_mode(lcd, false, false);
    // lcd_setup(lcd, false, true, false);
    lcd->text.set(lcd, "loading...");

    // event_subscribe(&mod_inst.rot.on_rotate, &__menu_rotate);
    // event_subscribe(&mod_inst.rot.sw.on_pressed, &__menu_press);
    // event_subscribe(&mod_inst.rot.sw.on_released, &__menu_release);
}

void menu_update(module_t *mod) {
    debug("updating menu");
    lcd->text.set(lcd, "frame");
    // ctrl_mgr_update(&mod->sys->clk);
    sleep(1000, TIME_PREC_MS);
}