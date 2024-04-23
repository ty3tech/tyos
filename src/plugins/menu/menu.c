#include "t3/modules/menu/module.h"
#include "t3/sys/os.h"
#include <t3/io/sn74595.h>

#define MENU_ITEM_COUNT 3

uint32_t i = 0;
lcd_t *lcd;
board_t *board;
char buf[100];
bool clear = false;
int press_count = 0;
int menu_index = 0;
char *menu_items[] = {
    "menu_number_1",
    "another_menu",
    "hey_more_menus"
};

void __clear_menu() {
    lcd_clear(lcd);
}

void __cycle_menu() {
    debug("menu pressed");
    rot_ctrl_t *rot = &mod_inst.rot;
    debug("menu rotated %i", rot->dir);
    menu_index += rot->dir;
    if (menu_index < 0) {
        menu_index = MENU_ITEM_COUNT;
    } else if (menu_index >= MENU_ITEM_COUNT) {
        menu_index = 0;
    }

    lcd->text.set(lcd, menu_items[menu_index]);
}


void __menu_rotate(void *sender, void *args) {
    rot_ctrl_t *rot = (rot_ctrl_t*)sender;
    // lcd_shift_cursor(lcd, rot->dir);
    lcd_shift_display(lcd, rot->dir);
    // lcd_move_cursor_by(lcd, rot->dir);
}

void __menu_press(void *sender, void *args) {
    __cycle_menu();
}

void __menu_release(void *sender, void *args) {
    debug("menu released");
}

void menu_init(module_t *mod, sys_t *sys) {
    debug("initializing menu");
    debug("initializing lcd");
    
    board = sys->board;


    // debug("creating shift_reg");
    // sn74595_t *sr = sn74595_init(
    //     &mod_inst.sr, 
    //     board_get_pin(board, 13), 
    //     board_get_pin(board, 15), 
    //     board_get_pin(board, 14), NULL, NULL, 1);
    // sr->bit_order = BIT_ORDER_MSB;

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
    

    lcd = &mod_inst.lcd;
    // lcd_set_display(lcd, true, true, true);
    // lcd_set_entry_mode(lcd, false, false);
    // lcd_set_function(lcd, false, true, false);
    lcd->text.set(lcd, "loading...");

    debug("initializing controls");
    rot_init(&mod_inst.rot, board_get_pin(board, 9), board_get_pin(board, 10), board_get_pin(board, 11), false);

    event_subscribe(&mod_inst.rot.on_rotate, &__menu_rotate);
    event_subscribe(&mod_inst.rot.sw.on_pressed, &__menu_press);
    event_subscribe(&mod_inst.rot.sw.on_released, &__menu_release);
}

void menu_update(module_t *mod) {
    // debug("updating menu");
    // lcd->text.set(lcd, "frame");
    ctrl_mgr_update(&mod->sys->clk);
    // sleep(1000, TIME_PREC_MS);
}