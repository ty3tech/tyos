#include "t3/modules/menu/module.h"
#include "t3/sys/os.h"
#include "t3/io/sn74595.h"
#include "t3/sys/messages.h"


#define MENU_ITEM_COUNT 3

typedef struct __menu_item {
    char *title;
    int index;
    struct __menu_item *parent;
    struct __menu_item *children;
    char child_count;
    void (*action)(void);
} menu_item_t;

typedef struct {
    bool menu_active;
    menu_item_t *active_menu;
    int selected_index;
    int menu_scroll;
} menu_state_t;



void __menu_item_reverb();
void __menu_item_close();
void __menu_item_back(); 


menu_item_t __action_item(char *title, void (*action)(void)) {
    return (menu_item_t) {
        .title = title,
        .action = action,
        .child_count = 0,
        .children = NULL
    };
}


menu_item_t menu = (menu_item_t){
    .title = "Main Menu",
    .action = NULL,
    .child_count = 3,
    .children = (menu_item_t[]){
        {
            .title = "reverb",
            .action = &__menu_item_reverb,
        },
        {
            .title = "controls",
            .action = NULL,
            .child_count = 2,
            .children = (menu_item_t[]){
                {
                    .title = "pot1",
                    .action = NULL,
                },
                {
                    .title = "back",
                    .action = &__menu_item_back,
                },
            }
        },
        {
            .title = "settings",
            .child_count = 2,
            .action = NULL,
            .children = (menu_item_t[]){
                {
                    .title = "screen",
                    .action = NULL,
                },
                {
                    .title = "back",
                    .action = &__menu_item_back,
                    .child_count = 0,
                    .children = NULL,
                }
            }
        },
        {
            .title = "exit",
            .action = &__menu_item_close,
        },
    }
};

menu_state_t menu_state = {
    .menu_active = false,
    .active_menu = NULL,
    .selected_index = 0,
    .menu_scroll = 0,
};


uint32_t i = 0;
lcd_t *lcd;
board_t *board;
rot_ctrl_t *rot;
char __titlef[24];


void __clear_menu() {
    lcd_clear(lcd);
}

void __print_menu_item(menu_item_t *item, int row) {
    sprintf(__titlef, "%i.%s\0", item->index, item->title);
    lcd_insert(lcd, row, 1, __titlef, true);
}

void __scroll_menu(int dir) {
    if (dir == 0) {
        return;
    }

    __clear_menu();
    
    menu_state.menu_scroll += dir;

    for (int i = 0; i < lcd->state.lines; i++) {
        if ((menu_state.menu_scroll + i) < menu_state.active_menu->child_count) {
            __print_menu_item(&menu_state.active_menu->children[menu_state.menu_scroll + i], i);
            // lcd_insert(lcd, i, 1, menu_state.active_menu->children[menu_state.menu_scroll + i].title, true);
        }
    }
}


void __select_menu_item(int index) {
    int offset = menu_state.selected_index - menu_state.menu_scroll;
    lcd_insert(lcd, offset, 0, " ", true);

    menu_state.selected_index = index;
    offset = menu_state.selected_index - menu_state.menu_scroll;
    if (offset < 0) {
        __scroll_menu(offset);
        // menu_state.menu_scroll += offset;
        lcd_insert(lcd, 0, 0, ">", true);
    } else if (offset >= lcd->state.lines) {
        __scroll_menu(offset - (lcd->state.lines - 1));
        // menu_state.menu_scroll += (offset - lcd->state.lines);
        lcd_insert(lcd, lcd->state.lines - 1, 0, ">", true);
    } else {
        lcd_insert(lcd, offset, 0, ">", true);
    }
}

void __load_menu(menu_item_t *menu) {
    menu_state.active_menu = menu;
    menu_state.selected_index = 0;
    menu_state.menu_scroll = 0;
    lcd_clear(lcd);

    char line = 0;
    // char title[24];
    for (int i = 0; i < menu->child_count; i++) {
        menu->children[i].index = i;
        if (line < lcd->state.lines) {
            // snprintf(title, 24, "%i.%s\0", i, menu->title);
            // lcd_move_cursor_row_col(lcd, line, 1);
            // lcd_append(lcd, item->title);
            __print_menu_item(&menu->children[i], line);
            // lcd_insert(lcd, line, 1, title, true);
        }
        
        line++;
    }
    
    // lcd_append(lcd, menu->title);
    __select_menu_item(menu_state.selected_index);
}

void __menu_item_reverb() {
    debug("REVERRRRB");
}

void __menu_item_close() {
    menu_state.menu_active = false;
    lcd_set_display(lcd, false, false, false);
}

void __menu_item_back() {
    debug("back pressed");
    if (menu_state.active_menu->parent != NULL) {
        __load_menu(menu_state.active_menu->parent);
    } else {
        __load_menu(&menu);
    }
}


void __menu_rotate(void *sender, void *args) {
    if (menu_state.menu_active) {
        // lcd_shift_cursor(lcd, rot->dir);
        // lcd_shift_display(lcd, rot->dir);
        // lcd_move_cursor_by(lcd, rot->dir);
        int new_index = menu_state.selected_index;

        new_index += rot->dir;
        if (new_index < 0) {
            new_index = 0;
        } else if (new_index >= menu_state.active_menu->child_count) {
            new_index = menu_state.active_menu->child_count - 1;
        }

        if (new_index != menu_state.selected_index) {
            __select_menu_item(new_index);
        }
    } else {
        menu_show();
    }
}

void __menu_press(void *sender, void *args) {
    if (menu_state.menu_active) {
        if (menu_state.active_menu->children[menu_state.selected_index].action != NULL) {
            menu_state.active_menu->children[menu_state.selected_index].action();
        } else if (menu_state.active_menu->children[menu_state.selected_index].children != NULL) {
            menu_state.active_menu->children[menu_state.selected_index].parent = menu_state.active_menu;
            __load_menu(&menu_state.active_menu->children[menu_state.selected_index]);
        } else {
            raise_error_msgf("Menu item '%s' has no action or children", menu_state.active_menu->title);
        }
    } else {
        menu_show();
    }
    // __cycle_menu();
}

void __menu_release(void *sender, void *args) {
    debug("menu released");
}

void menu_hide() {
    lcd_set_display(lcd, false, false, false);
    menu_state.menu_active = false;
    menu_state.active_menu = NULL;
    menu_state.selected_index = 0;
}

void menu_show() {
    lcd_set_display(lcd, true, false, false);
    menu_state.menu_active = true;
    __load_menu(&menu);
}

void __on_syscomm_msg_receive(void *sender, void *args) {
    syscomm_msg_t *msg = (syscomm_msg_t *)args;

    debug("syscomm message received, type=%d", msg->type);
}

code_t menu_init() {
    debug("initializing menu");


    
    debug("initializing lcd");
    
    board = mod_inst.base.sys->board;
    rot = &mod_inst.rot;


    // debug("creating shift_reg");
    // sn74595_t *sr = sn74595_init(
    //     &mod_inst.sr, 
    //     board_get_pin(board, 13), 
    //     board_get_pin(board, 15), 
    //     board_get_pin(board, 14), NULL, NULL, 1);
    // sr->bit_order = BIT_ORDER_MSB;

    lcd_init_4pin(&mod_inst.lcd, 
        board_get_pin(board, 20), //en
        NULL,
        // board_get_pin(board, 18), //rw
        board_get_pin(board, 21), //rs
        board_get_pin(board, 16), //d4
        board_get_pin(board, 17), //d5
        board_get_pin(board, 18), //d6
        board_get_pin(board, 19), //d7
        true); 
    

    lcd = &mod_inst.lcd;
    // lcd_set_display(lcd, true, true, true);
    // lcd_set_entry_mode(lcd, false, false);
    // lcd_set_function(lcd, false, true, false);
    lcd_write(lcd, "loading...");
    // lcd->text.set(lcd, "loading...");

    debug("initializing controls");
    rot_init(&mod_inst.rot, board_get_pin(board, 6), board_get_pin(board, 7), board_get_pin(board, 8), false);
    // rot_init(&mod_inst.rot, board_get_pin(board, 9), board_get_pin(board, 10), board_get_pin(board, 11), false);

    pot_init(&mod_inst.pot1, board_get_adc(sys.board, 0), 0, 1.0, NULL);
    pot_init(&mod_inst.pot2, board_get_adc(sys.board, 1), 0, 1.0, NULL);
    pot_init(&mod_inst.pot3, board_get_adc(sys.board, 2), 0, 1.0, NULL);

    event_subscribe(&mod_inst.rot.on_rotate, &__menu_rotate);
    event_subscribe(&mod_inst.rot.sw.on_pressed, &__menu_press);
    event_subscribe(&mod_inst.rot.sw.on_released, &__menu_release);

    menu_hide();

    return CODE_SUCCESS;
}

code_t menu_get_comm_streams(stream_t **send, stream_t **recv) {
    uart_t *uart = board_get_uart(mod_inst.base.sys->board, 1);

    *send = &uart->stream;
    *recv = &uart->stream;

    event_subscribe(&sys.comm.on_msg_receive, &__on_syscomm_msg_receive);
    
    return CODE_SUCCESS;
}


void __enum_ctrls_response(void *sender, void *args) {
    syscomm_msg_enum_ctrls_t *msg = (syscomm_msg_enum_ctrls_t *)args;
    if (msg->base.is_response) {
        debug("enum ctrls response received, count=%i", msg->ctrl_info_cnt);

    }
}

code_t menu_start() {
    sys_comm_handle_msg(SYSCOMM_MSG_ENUM_CTRLS, &__enum_ctrls_response);
    
    syscomm_msg_enum_ctrls_t msg = {0};
    sys_comm_msg_enum_ctrls_init(&msg, 0, NULL);
    sys_comm_send(&sys.comm, &msg.base);

    menu_show();
    return CODE_SUCCESS;
}


code_t menu_update() {
    // debug("updating menu");
    // lcd->text.set(lcd, "frame");
    ctrl_mgr_update(&mod_inst.base.sys->clk);
    // sleep(1000, TIME_PREC_MS);

    return CODE_SUCCESS;
}