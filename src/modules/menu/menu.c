#include "t3/modules/menu/module.h"
#include "t3/sys/os.h"
#include "t3/io/sn74595.h"
#include "t3/sys/messages.h"
#include "t3/io/irq.h"
#include "t3/props.h"



menu_t menu = {
    .state = {
        .root = NULL,
        .menu_active = false,
        .active_menu = NULL,
        .selected_index = 0,
        .menu_scroll = 0,
        .on_rotate = NULL,
        .load_menu = NULL,
    }
};



// uint32_t i = 0;
lcd_t *lcd;
board_t *board;
rot_ctrl_t *rot;
char __titlef[24];

void menu_item_back() {
    menu_nav_back(&menu.state);
    // debug("back pressed");
    // menu.state.on_rotate = NULL;
    // if (menu.state.active_menu->parent != NULL) {
    //     __load_menu(menu.state.active_menu->parent);
    // } else {
    //     __load_menu(&main_menu);
    // }
}

void add_back_menu_item(menu_item_t *menu) {
    menu_item_create_child(menu, "back", &menu_item_back);
}



static void __clear_menu() {
    lcd_clear(lcd);
}

static void __print_menu_item(menu_item_t *item, int row) {
    sprintf(__titlef, "%i.%s\0", item->index, item->title);
    lcd_insert(lcd, row, 1, __titlef, true);
}

static void __scroll_menu(int dir) {
    if (dir == 0) {
        return;
    }

    __clear_menu();
    
    menu.state.menu_scroll += dir;

    for (int i = 0; i < lcd->state.lines; i++) {
        if ((menu.state.menu_scroll + i) < menu.state.active_menu->child_count) {
            __print_menu_item(menu.state.active_menu->children[menu.state.menu_scroll + i], i);
            // lcd_insert(lcd, i, 1, menu.state.active_menu->children[menu.state.menu_scroll + i].title, true);
        }
    }
}

static void __select_menu_item(int index) {
    int offset = menu.state.selected_index - menu.state.menu_scroll;
    lcd_insert(lcd, offset, 0, " ", true);

    menu.state.selected_index = index;
    offset = menu.state.selected_index - menu.state.menu_scroll;
    if (offset < 0) {
        __scroll_menu(offset);
        // menu.state.menu_scroll += offset;
        lcd_insert(lcd, 0, 0, ">", true);
    } else if (offset >= lcd->state.lines) {
        __scroll_menu(offset - (lcd->state.lines - 1));
        // menu.state.menu_scroll += (offset - lcd->state.lines);
        lcd_insert(lcd, lcd->state.lines - 1, 0, ">", true);
    } else {
        lcd_insert(lcd, offset, 0, ">", true);
    }
}

static void __load_menu(menu_item_t *item) {
    lcd_clear(lcd);

    menu.state.active_menu = item;
    menu.state.selected_index = 0;
    menu.state.menu_scroll = 0;
    menu.state.on_rotate = NULL;

    char line = 0;
    // char title[24];
    for (int i = 0; i < item->child_count; i++) {
        item->children[i]->index = i;
        if (line < lcd->state.lines) {
            // snprintf(title, 24, "%i.%s\0", i, menu->title);
            // lcd_move_cursor_row_col(lcd, line, 1);
            // lcd_append(lcd, item->title);
            __print_menu_item(item->children[i], line);
            // lcd_insert(lcd, line, 1, title, true);
        }
        
        line++;
    }
    
    // lcd_append(lcd, menu->title);
    __select_menu_item(menu.state.selected_index);
}

static void __menu_item_close(menu_item_t *self) {
    menu.state.menu_active = false;
    lcd_set_display(lcd, false, false, false);
}

static void *__menu_rotate(event_t *event, void *sender, void *args, void *state) {
    if (menu.state.menu_active) {
        if (menu.state.on_rotate != NULL && menu.state.on_rotate(rot->dir)) {
            return NULL;
        }
        
        // lcd_shift_cursor(lcd, rot->dir);
        // lcd_shift_display(lcd, rot->dir);
        // lcd_move_cursor_by(lcd, rot->dir);
        int new_index = menu.state.selected_index;

        new_index += rot->dir;
        if (new_index < 0) {
            new_index = 0;
        } else if (new_index >= menu.state.active_menu->child_count) {
            new_index = menu.state.active_menu->child_count - 1;
        }

        if (new_index != menu.state.selected_index) {
            __select_menu_item(new_index);
        }
    } else {
        menu_show();
    }

    return NULL;
}

static void *__menu_press(event_t *event, void *sender, void *args, void *state) {
    if (menu.state.menu_active) {
        menu_item_invoke(menu.state.active_menu->children[menu.state.selected_index], &menu.state);
        // if (menu.state.active_menu->children[menu.state.selected_index].action != NULL) {
        //     menu.state.active_menu->children[menu.state.selected_index].action();
        // } else if (menu.state.active_menu->children[menu.state.selected_index].children != NULL) {
        //     menu.state.active_menu->children[menu.state.selected_index].parent = menu.state.active_menu;
        //     __load_menu(&menu.state.active_menu->children[menu.state.selected_index]);
        // } else {
        //     raise_error_msgf("Menu item '%s' has no action or children", menu.state.active_menu->title);
        // }
    } else {
        menu_show();
    }
    // __cycle_menu();
    return NULL;
}

static void *__menu_release(event_t *event, void *sender, void *args, void *state) {
    debug("menu released");
    return NULL;
}

void menu_hide() {
    lcd_set_display(lcd, false, false, false);
    menu.state.menu_active = false;
    menu.state.active_menu = NULL;
    menu.state.selected_index = 0;
}

void menu_show() {
    lcd_set_display(lcd, true, false, false);
    menu.state.menu_active = true;
    __load_menu(&menu.main);
}

static void __init_main_menu() {
    menu_hide();
    menu.state.root = &menu.main;
    menu.state.load_menu = &__load_menu;

    menu_item_init(&menu.main, "main menu", NULL);
    menu_item_init(&menu.controls, "controls", NULL);
    add_back_menu_item(&menu.controls);
    menu_item_init(&menu.settings, "settings", NULL);
    add_back_menu_item(&menu.settings);
    menu_item_init(&menu.exit, "exit", &__menu_item_close);

    menu_item_add_child(&menu.main, &menu.controls);
    menu_item_add_child(&menu.main, &menu.settings);
    menu_item_add_child(&menu.main, &menu.exit);
}

code_t menu_exit() {
    debug("exiting menu");
    return CODE_SUCCESS;
}


code_t menu_update() {
    // debug("updating menu");
    // lcd->text.set(lcd, "frame");
    ctrl_mgr_update(&mod.base.sys->clk);
    // sleep_time(1000, TIME_PREC_MS);

    

    module_comms_update();

    return CODE_SUCCESS;
}

code_t menu_start() {
    __init_main_menu();
    lcd_writeline(lcd, 0, "loading...");
    // menu_show();

    // test_serializer();
    module_comms_init();
    
    return CODE_SUCCESS;
}


code_t menu_init() {
    debug("initializing lcd");
    
    board = mod.base.sys->board;
    rot = &mod.rot;

    ctrl_mgr_init(sys.board, false);

    lcd_init_4pin(&mod.lcd, 
        board_get_pin(board, 20), //en
        NULL,
        // board_get_pin(board, 18), //rw
        board_get_pin(board, 21), //rs
        board_get_pin(board, 16), //d4
        board_get_pin(board, 17), //d5
        board_get_pin(board, 18), //d6
        board_get_pin(board, 19), //d7
        true); 
    
    lcd = &mod.lcd;
    lcd_write(lcd, "loading...");

    debug("initializing controls");
    rot_init(&mod.rot, 
        board_get_pin(board, 6), 
        board_get_pin(board, 7), 
        board_get_pin(board, 8), false);

    pot_init(&mod.pot1, board_get_adc(sys.board, 0), 0, 1.0, NULL);
    pot_init(&mod.pot2, board_get_adc(sys.board, 1), 0, 1.0, NULL);
    pot_init(&mod.pot3, board_get_adc(sys.board, 2), 0, 1.0, NULL);

    event_subscribe(&mod.rot.on_rotate, &__menu_rotate, NULL);
    event_subscribe(&mod.rot.sw.on_pressed, &__menu_press, NULL);
    event_subscribe(&mod.rot.sw.on_released, &__menu_release, NULL);


    // debug("GPIO claims available:");
    // hw_claims_print(&sys.board->gpio_claims, false, true);

    return CODE_SUCCESS;
}
