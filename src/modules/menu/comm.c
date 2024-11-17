#include "t3/modules/menu/module.h"
#include "t3/core/events.h"



static bool __props_loaded = false;
static syscomm_msg_prop_value_t __msg_prop_value = {0};
static len_t *__iprop = NULL;
static ext_prop_t **__ext_props = NULL;
ticks_t __last_syscomm_msg = 0;
// syscomm_msg_ping_t __ping = {0};


static bool __change_control_value(int delta) {
    ext_prop_t *ext_prop = (ext_prop_t *)menu.state.active_menu->impl;

    if (datatype_is_decimal(ext_prop->prop->datatype)) {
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

    menu.state.on_rotate = &__change_control_value;

    lcd_clear(lcd);
    char str[24];
    sprintf(str, "%s: %s", ext_prop->prop->name, datatype_to_string(ext_prop->prop->datatype, ext_prop->pvalue, ext_prop->len));
    lcd_writeline(lcd, 0, str);
    if (ext_prop->prop->description != NULL) {
        lcd_writeline(lcd, 1, ext_prop->prop->description);
    }
}

static void *__prop_value_msg_handler(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_prop_value_t *msg = (syscomm_msg_prop_value_t *)args;
    if (msg->base.is_response) {
        debug("prop value response received, prop_id=%i, value=%i", msg->prop_id, msg->pvalue);

        ext_prop_t *ext_prop = prop_find_ext(msg->prop_id);

        if (ext_prop != NULL) {
            ext_prop->pvalue = msg->pvalue;

            if (menu.state.menu_active && menu.state.active_menu != NULL && menu.state.active_menu->impl != NULL) {
                ext_prop_t* active_menu_prop = menu.state.active_menu->impl;
                if (active_menu_prop != NULL && active_menu_prop->prop != NULL
                    && active_menu_prop->prop->id == ext_prop->prop->id) {
                    __select_control(menu.state.active_menu);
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
        //         if (menu.state.active_menu == &__menu_controls) {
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
            mem->free(__iprop);
            __iprop = NULL;
        }

        if (__ext_props != NULL) {
            mem->free(__ext_props);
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

        char frame_inc = 1;
        // init controls menu
        for (int g = 0; g < msg->group_count; g++) {
            prop_group_t *group = &msg->groups[g];
            ext_prop_group_t *ext_group = prop_group_register_ext(group);
            menu_item_t *group_menu = menu_item_create_child(&menu.controls, ext_group->group->name, NULL);
            group->impl = ext_group;

            for (int p = 0; p < ext_group->group->prop_count; p++) {
                menu_item_t *prop = menu_item_create_child(group_menu, 
                    ext_group->group->props[p]->name, &__select_control);
                prop->impl = ext_group->ext_props[p];
            }

            menu_item_create_child(group_menu, "back", &menu_item_back);

            // for (p = 0; p < msg->prop_count; p++) {
            //     os_reg_frame_func(&__init_prop_values, sys.clk.cur_frame + (frame_inc++), &ext_group->ext_props[p]->prop->id);
            //     // syscomm_msg_prop_value_get_req_init(&__msg_prop_value, msg->props[p].id);
            //     // syscomm_req(&sys.comm, &__msg_prop_value.base);
            // }
        }

        __iprop = mem->alloc0(sizeof(len_t));
        __ext_props = prop_ext_all(__iprop);

        __props_loaded = true;        
    } else {
        error(CODE_INVALID_DATA, "received get_props request instead of response");
    }

    return NULL;
}

// static void *__on_syscomm_msg_receive(event_t *event, void *sender, void *args, void *state) {
//     syscomm_msg_t *msg = (syscomm_msg_t *)args;
    
//     debug("syscomm message received, type=%d", msg->type);
//     return NULL;
// }

code_t menu_get_comm_streams(stream_t **send, stream_t **recv) {
    debug("initializing syscomm uart");
    uart_t *comm_uart = board_get_uart(sys.board, 1);
    comm_uart->tx = board_get_pin(sys.board, 4);
    comm_uart->rx = board_get_pin(sys.board, 5);
    comm_uart->config.cts = board_get_pin(sys.board, 10);
    comm_uart->config.rts = board_get_pin(sys.board, 11);
    comm_uart->config.use_rbufs = true;
    comm_uart->config.use_fifo = false;
    uart_init_inst(comm_uart, comm_uart->inst_num);
    uart_irq_enable(comm_uart, true, true);
    
    *send = &comm_uart->stream;
    *recv = &comm_uart->stream;

    // event_subscribe(&sys.comm.on_msg_receive, &__on_syscomm_msg_receive, NULL);
    
    return CODE_SUCCESS;
}

void module_comms_update() {
    if (__ext_props != NULL || __iprop != NULL) {
        __request_prop_values();
    }

    if (!__props_loaded && time_convert(sys.clk.ticks - __last_syscomm_msg, TIME_PREC_TICKS, TIME_PREC_S) > 5) {
        __last_syscomm_msg = sys.clk.ticks;
        syscomm_req(&sys.comm, &syscomm_msg_get_props_req_create()->base);
        // syscomm_req(&sys.comm, &__ping.base);
        // __ping.ping_cnt++;
    }
}

void module_comms_init() {
    // syscomm_msg_ping_init(&__ping, 0);
    syscomm_reg_msg_handler(&SYSCOMM_MSG_GET_PROPS, &__get_props_msg_handler);
    syscomm_reg_msg_handler(&SYSCOMM_MSG_PROP_VALUE, &__prop_value_msg_handler);
    // module_comms_init();


    // syscomm_reg_msg_handler(SYSCOMM_MSG_ENUM_CTRLS, &__enum_ctrls_response);
    
    syscomm_msg_get_props_t *__get_props = syscomm_msg_get_props_req_create();
    // syscomm_msg_get_props_req_init(__get_props);
    syscomm_req(&sys.comm, &__get_props->base);
}


