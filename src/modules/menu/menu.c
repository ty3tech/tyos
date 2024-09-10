#include "t3/modules/menu/module.h"
#include "t3/sys/os.h"
#include "t3/io/sn74595.h"
#include "t3/sys/messages.h"
#include "t3/io/irq.h"
#include "t3/props.h"




// typedef struct {
//     char *name;
//     prop_id_t id;
//     char *description;
//     datatype_t datatype;
//     void *pvalue;
//     len_t len;
// } prop_info_t;

// static prop_info_t *__create_prop_info(prop_t *prop) {
//     prop_info_t *inf = talloc(sizeof(prop_info_t));
//     inf->name = prop->name;
//     inf->id = prop->id;
//     inf->description = prop->description;
//     inf->datatype = prop->datatype;
//     inf->pvalue = NULL;
//     inf->len = 0;
//     return inf;
// }

// menu_state_t menu_state = {
//     .menu_active = false,
//     .active_menu = NULL,
//     .selected_index = 0,
//     .menu_scroll = 0,
// };


static bool __props_loaded = false;
static syscomm_msg_prop_value_t __msg_prop_value = {0};

menu_state_t menu_state = {
    .root = NULL,
    .menu_active = false,
    .active_menu = NULL,
    .selected_index = 0,
    .menu_scroll = 0,
    .on_rotate = NULL,
    .load_menu = NULL,
};
menu_item_t main_menu = {0};
static menu_item_t __menu_controls = {0};
static menu_item_t __menu_settings = {0};
static menu_item_t __menu_exit = {0};


// uint32_t i = 0;
lcd_t *lcd;
board_t *board;
rot_ctrl_t *rot;
char __titlef[24];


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
    
    menu_state.menu_scroll += dir;

    for (int i = 0; i < lcd->state.lines; i++) {
        if ((menu_state.menu_scroll + i) < menu_state.active_menu->child_count) {
            __print_menu_item(menu_state.active_menu->children[menu_state.menu_scroll + i], i);
            // lcd_insert(lcd, i, 1, menu_state.active_menu->children[menu_state.menu_scroll + i].title, true);
        }
    }
}


static void __select_menu_item(int index) {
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

static void __load_menu(menu_item_t *menu) {
    lcd_clear(lcd);

    menu_state.active_menu = menu;
    menu_state.selected_index = 0;
    menu_state.menu_scroll = 0;
    menu_state.on_rotate = NULL;

    char line = 0;
    // char title[24];
    for (int i = 0; i < menu->child_count; i++) {
        menu->children[i]->index = i;
        if (line < lcd->state.lines) {
            // snprintf(title, 24, "%i.%s\0", i, menu->title);
            // lcd_move_cursor_row_col(lcd, line, 1);
            // lcd_append(lcd, item->title);
            __print_menu_item(menu->children[i], line);
            // lcd_insert(lcd, line, 1, title, true);
        }
        
        line++;
    }
    
    // lcd_append(lcd, menu->title);
    __select_menu_item(menu_state.selected_index);
}


static void __menu_item_close(menu_item_t *self) {
    menu_state.menu_active = false;
    lcd_set_display(lcd, false, false, false);
}

static void __menu_item_back() {
    menu_nav_back(&menu_state);
    // debug("back pressed");
    // menu_state.on_rotate = NULL;
    // if (menu_state.active_menu->parent != NULL) {
    //     __load_menu(menu_state.active_menu->parent);
    // } else {
    //     __load_menu(&main_menu);
    // }
}

static void __add_back_menu_item(menu_item_t *menu) {
    menu_item_create_child(menu, "back", &__menu_item_back);
}

static void *__menu_rotate(event_t *event, void *sender, void *args, void *state) {
    if (menu_state.menu_active) {
        if (menu_state.on_rotate != NULL && menu_state.on_rotate(rot->dir)) {
            return NULL;
        }
        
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

    return NULL;
}

static void *__menu_press(event_t *event, void *sender, void *args, void *state) {
    if (menu_state.menu_active) {
        menu_item_invoke(menu_state.active_menu->children[menu_state.selected_index], &menu_state);
        // if (menu_state.active_menu->children[menu_state.selected_index].action != NULL) {
        //     menu_state.active_menu->children[menu_state.selected_index].action();
        // } else if (menu_state.active_menu->children[menu_state.selected_index].children != NULL) {
        //     menu_state.active_menu->children[menu_state.selected_index].parent = menu_state.active_menu;
        //     __load_menu(&menu_state.active_menu->children[menu_state.selected_index]);
        // } else {
        //     raise_error_msgf("Menu item '%s' has no action or children", menu_state.active_menu->title);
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
    menu_state.menu_active = false;
    menu_state.active_menu = NULL;
    menu_state.selected_index = 0;
}

void menu_show() {
    lcd_set_display(lcd, true, false, false);
    menu_state.menu_active = true;
    __load_menu(&main_menu);
}

static void *__on_syscomm_msg_receive(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_t *msg = (syscomm_msg_t *)args;
    
    debug("syscomm message received, type=%d", msg->type);
    return NULL;
}

static bool __change_control_value(int delta) {
    ext_prop_t *ext_prop = (ext_prop_t *)menu_state.active_menu->impl;

    if (datatype_is_float(ext_prop->prop->datatype)) {
        float value = *(float *)ext_prop->pvalue;
        value += delta * 0.1;
        ext_prop->prop->set_value(ext_prop->prop, &value, 1);
    } else if (datatype_is_int(ext_prop->prop->datatype)) {
        int value = *(int *)ext_prop->pvalue;
        value += delta;
        ext_prop->prop->set_value(ext_prop->prop, &value, 1);
    } else if (ext_prop->prop->datatype == DATATYPE_BOOL) {
        bool value = *(bool *)ext_prop->pvalue;
        value = !value;
        ext_prop->prop->set_value(ext_prop->prop, &value, 1);
    } else {
        return false;
    }

    syscomm_msg_prop_value_set_req_init(&__msg_prop_value, ext_prop->prop->id, ext_prop->pvalue, ext_prop->len);
    syscomm_req(&sys.comm, &__msg_prop_value.base);
    return true;
}

static void __select_control(menu_item_t *self) {
    ext_prop_t *ext_prop = (ext_prop_t *)self->impl;
    debug("selected control: %s", ext_prop->prop->name);

    menu_state.on_rotate = &__change_control_value;

    lcd_clear(lcd);
    char str[24];
    sprintf(str, "%s: %s", ext_prop->prop->name, datatype_to_string(ext_prop->prop->datatype, ext_prop->pvalue, ext_prop->len));
    lcd_writeline(lcd, 0, str);
    if (ext_prop->prop->description != NULL) {
        lcd_writeline(lcd, 1, ext_prop->prop->description);
    }
}

static void __init_main_menu() {
    menu_hide();
    menu_state.root = &main_menu;
    menu_state.load_menu = &__load_menu;

    menu_item_init(&main_menu, "main menu", NULL);
    menu_item_init(&__menu_controls, "controls", NULL);
    __add_back_menu_item(&__menu_controls);
    menu_item_init(&__menu_settings, "settings", NULL);
    __add_back_menu_item(&__menu_settings);
    menu_item_init(&__menu_exit, "exit", &__menu_item_close);

    menu_item_add_child(&main_menu, &__menu_controls);
    menu_item_add_child(&main_menu, &__menu_settings);
    menu_item_add_child(&main_menu, &__menu_exit);
}

static void *__prop_value_msg_handler(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_prop_value_t *msg = (syscomm_msg_prop_value_t *)args;
    if (msg->base.is_response) {
        debug("prop value response received, prop_id=%i, value=%i", msg->prop_id, msg->pvalue);

        ext_prop_t *ext_prop = prop_find_ext(msg->prop_id);

        if (ext_prop != NULL) {
            ext_prop->pvalue = msg->pvalue;

            if (menu_state.menu_active && menu_state.active_menu != NULL && menu_state.active_menu->impl != NULL) {
                ext_prop_t* active_menu_prop = menu_state.active_menu->impl;
                if (active_menu_prop != NULL && active_menu_prop->prop != NULL
                    && active_menu_prop->prop->id == ext_prop->prop->id) {
                    __select_control(menu_state.active_menu);
                }
            }
        }
        
        // for (int i = 0; i < __menu_controls.child_count; i++) {
        //     menu_item_t *ctrl_menu = __menu_controls.children[i];
        //     prop_info_t *inf = (prop_info_t *)ctrl_menu->impl;
        //     if (inf->id == msg->prop_id) {
        //         debug("updated control: %s, value=%s", inf->name, datatype_to_string(inf->datatype, msg->pvalue, 1));
        //         inf->pvalue = msg->pvalue;
        //         inf->len = msg->len;
        //         if (menu_state.active_menu == &__menu_controls) {
        //             __select_control(ctrl_menu);
        //         }
        //         break;
        //     }
        // }

        syscomm_msg_prop_value_runtime.reset(&__msg_prop_value);
    } else {
        warn("received prop value request instead of response");
        syscomm_msg_prop_value_get_rsp_init(&__msg_prop_value);
        syscomm_rsp(&sys.comm, &__msg_prop_value.base);
    }
    return NULL;
}

static void __init_prop_values(ext_prop_t *prop) {
    debug("requesting init prop values: prop_id=%i (%s)", prop->prop->id, prop->prop->name);
    syscomm_msg_prop_value_get_req_init(&__msg_prop_value, prop->prop->id);
    syscomm_req(&sys.comm, &__msg_prop_value.base);

    // len_t prop_count;
    // ext_prop_t **props = prop_ext_all(&prop_count);

    // for (int p = 0; p < prop_count; p++) {
    //     syscomm_msg_prop_value_get_req_init(&__msg_prop_value, props[p]->prop->id);
    //     syscomm_req(&sys.comm, &__msg_prop_value.base);
    // }
}

static len_t *__iprop = NULL;
static ext_prop_t **__ext_props = NULL;

static void __request_prop_values() {
    if (__msg_prop_value.prop_id != 0) {
        // request already in progress, wait for it to finish
        return;
    }
    if (__iprop != NULL && *__iprop > 0 && __ext_props != NULL) {
        __init_prop_values(__ext_props[--(*__iprop)]);
    }
    
    if (__iprop == NULL || *__iprop == 0 || __ext_props == NULL) {
        if (__iprop != NULL) {
            mem.free(__iprop);
            __iprop = NULL;
        }

        if (__ext_props != NULL) {
            mem.free(__ext_props);
            __ext_props = NULL;
        }

        info("all prop values initialized, menu has finished loading");
    }
}

static void *__get_props_msg_handler(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_get_props_t *msg = (syscomm_msg_get_props_t *)args;
    if (msg->base.is_response) {
        debug("get props response received, initializing controls menu: groups=%i, props=", msg->prop_count, msg->prop_count);
        int p = 0;
        __init_main_menu();

        char frame_inc = 1;
        // init controls menu
        for (int g = 0; g < msg->group_count; g++) {
            prop_group_t *group = &msg->groups[g];
            ext_prop_group_t *ext_group = prop_group_register_ext(group);
            menu_item_t *group_menu = menu_item_create_child(&__menu_controls, ext_group->group->name, NULL);
            group->impl = ext_group;

            for (int p = 0; p < ext_group->group->prop_count; p++) {
                menu_item_t *prop = menu_item_create_child(group_menu, 
                    ext_group->group->props[p]->name, &__select_control);
                prop->impl = ext_group->ext_props[p];
            }

            menu_item_create_child(group_menu, "back", &__menu_item_back);

            // for (p = 0; p < msg->prop_count; p++) {
            //     os_reg_frame_func(&__init_prop_values, sys.clk.cur_frame + (frame_inc++), &ext_group->ext_props[p]->prop->id);
            //     // syscomm_msg_prop_value_get_req_init(&__msg_prop_value, msg->props[p].id);
            //     // syscomm_req(&sys.comm, &__msg_prop_value.base);
            // }
        }

        __iprop = mem.alloc0(sizeof(len_t));
        __ext_props = prop_ext_all(__iprop);

        __props_loaded = true;        
    } else {
        error(CODE_INVALID_DATA, "received get_props request instead of response");
    }

    return NULL;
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

code_t menu_get_comm_streams(stream_t **send, stream_t **recv) {
    debug("initializing syscomm uart");
    uart_t *comm_uart = board_get_uart(sys.board, 1);
    comm_uart->tx = board_get_pin(sys.board, 4);
    comm_uart->rx = board_get_pin(sys.board, 5);
    comm_uart->config.cts = board_get_pin(sys.board, 10);
    comm_uart->config.rts = board_get_pin(sys.board, 11);
    comm_uart->config.use_rbufs = true;
    uart_init_inst(comm_uart, comm_uart->inst_num);
    uart_irq_enable(comm_uart, true, true);
    
    *send = &comm_uart->stream;
    *recv = &comm_uart->stream;

    event_subscribe(&sys.comm.on_msg_receive, &__on_syscomm_msg_receive, NULL);
    
    return CODE_SUCCESS;
}


syscomm_msg_ping_t __ping = {0};
ticks_t __last_syscomm_msg = 0;


code_t menu_start() {
    // syscomm_msg_ping_init(&__ping, 0);
    syscomm_reg_msg_handler(&SYSCOMM_MSG_GET_PROPS, &__get_props_msg_handler);
    syscomm_reg_msg_handler(&SYSCOMM_MSG_PROP_VALUE, &__prop_value_msg_handler);
    // module_comms_init();

    menu_show();

    syscomm_req(&sys.comm, &syscomm_msg_get_props_req_create()->base);

    __last_syscomm_msg = sys.clk.ticks;

    // test_serializer();
    
    return CODE_SUCCESS;
}

code_t menu_update() {
    if (__ext_props != NULL || __iprop != NULL) {
        __request_prop_values();
    }
    
    // debug("updating menu");
    // lcd->text.set(lcd, "frame");
    ctrl_mgr_update(&mod.base.sys->clk);
    // sleep_time(1000, TIME_PREC_MS);

    if (!__props_loaded && time_convert(sys.clk.ticks - __last_syscomm_msg, TIME_PREC_TICKS, TIME_PREC_S) > 5) {
        __last_syscomm_msg = sys.clk.ticks;
        syscomm_req(&sys.comm, &syscomm_msg_get_props_req_create()->base);
        // syscomm_req(&sys.comm, &__ping.base);
        // __ping.ping_cnt++;
    }

    return CODE_SUCCESS;
}

code_t menu_exit() {
    debug("exiting menu");
    return CODE_SUCCESS;
}