#include "t3/modules/digihell/module.h"
#include "t3/core/events.h"

#define CONTROL_COUNT 4

// typedef struct {
//     ctrl_id_t ctrl_id;
//     ctrl_type_t ctrl_type;
//     bool can_bind;
//     bool can_read;
//     bool can_write;
//     bool can_subscribe;
// } ctrl_info_t;

static void *__ping(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_ping_t *msg = args;

    if (!msg->base.is_response) {
        debug("DIGIHELL received ping msg %i", msg->ping_cnt);
        // msg->base.is_response = true;
        // syscomm_send(&sys.comm, &msg->base);
    } else {
        debug("ping response received");
    }
}


// static void __enum_controls(void *sender, void *args) {
//     syscomm_msg_enum_ctrls_t *msg = args;
    
//     if (!msg->base.is_response) {
//         msg->base.is_response = true;
//         msg->ctrl_info_cnt = CONTROL_COUNT;
//         ctrl_info_t info[] = {
//             {
//                 .ctrl_id = mod.rot1.base.id,
//                 .ctrl_type = CTRL_TYPE_ROT
//             }, {
//                 .ctrl_id = mod.pot1.base.id,
//                 .ctrl_type = CTRL_TYPE_POT
//             }, {
//                 .ctrl_id = mod.pot2.base.id,
//                 .ctrl_type = CTRL_TYPE_POT
//             }, {
//                 .ctrl_id = mod.pot3.base.id,
//                 .ctrl_type = CTRL_TYPE_POT
//             }
//         };
//         msg->ctrl_info = info;
//         syscomm_rsp(&sys.comm, &msg->base);
//     }
// }

static void *__prop_value_msg_handler(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_prop_value_t *msg = args;
    debug("receieved prop_value_get msg, prop_id=%i", msg->prop_id);
    msg = syscomm_msg_prop_value_get_rsp_create(msg);
    syscomm_rsp(&sys.comm, &msg->base);
    return NULL;
}

static void *__get_props_req(event_t *event, void *sender, void *args, void *state) {
    int i;
    syscomm_msg_get_props_t *msg = args;

    if (msg->base.is_response) {
        error(CODE_INVALID_ACTION, "received get_props but not a request");
        return NULL;
    }
    
    // prop_t** props = prop_all(&msg->prop_count);
    // msg->props = mem->alloc(sizeof(prop_t*) * msg->prop_count);
    // for (i = 0; i < msg->prop_count; i++) {
    //     msg->props[i] = *props[i];
    // }

    syscomm_msg_get_props_rsp(msg);

    // prop_group_t **groups = prop_group_all(&msg->group_count);
    // msg->groups = mem->alloc(sizeof(prop_group_t*) * msg->group_count);
    // for (i = 0; i < msg->group_count; i++) {
    //     msg->groups[i] = *groups[i];
    // }

    syscomm_rsp(&sys.comm, &msg->base);
    
    // for (int i = 0; i < mod.player.base.mixer.channel_count; i++) {
    //     for (int ip = 0; ip < PLUGINS_PER_CHANNEL; ip++) {
    //         if (mod.player.base.mixer.channels[i].plugins[ip] != NULL && 
    //             mod.player.base.mixer.channels[i].plugins[ip]->props.prop_count > 0) {
    //             msg->prop_count++;
    //             mem->realloc(msg->props, sizeof(prop_group_t) * msg->prop_count + mod.player.base.mixer.channels[i].plugins[ip]->props.prop_count);
    //         }
    //     }
    // }

    // msg->base.is_response = true;

    // if (!msg->base.is_response) {
    //     debug("received get_props req");

    //     msg->prop_count = 3;
    //     msg->props = (prop_t[]){
    //         {
    //             .name = "chorus_speed",
    //             .datatype = DATATYPE_FLOAT32,
    //             .actions = PROP_ACTION_READ | PROP_ACTION_WRITE | PROP_ACTION_BIND
    //         }
    //     };
    // }
    return NULL;
}

code_t digihell_get_streams(stream_t **send, stream_t **recv) {
    debug("initializing syscomm uart");
    uart_t *comm_uart = board_get_uart(sys.board, 1);
    comm_uart->tx = board_claim_pin(mod.base.sys->board, 8);
    comm_uart->rx = board_claim_pin(mod.base.sys->board, 9);
    comm_uart->config.cts = board_claim_pin(mod.base.sys->board, 10);
    comm_uart->config.rts = board_claim_pin(mod.base.sys->board, 11);
    comm_uart->config.use_rbufs = true;
    comm_uart->config.use_fifo = false;
    uart_init_inst(comm_uart, comm_uart->inst_num);
    uart_irq_enable(comm_uart, true, true);

    *send = &comm_uart->stream;
    *recv = &comm_uart->stream;

    return CODE_SUCCESS;
}



void initialize_comm() {
    syscomm_reg_msg_handler(&SYSCOMM_MSG_PING, &__ping);
    // syscomm_reg_msg_handler(&SYSCOMM_MSG_ENUM_CTRLS, &__enum_controls);
    syscomm_reg_msg_handler(&SYSCOMM_MSG_GET_PROPS, &__get_props_req);
    syscomm_reg_msg_handler(&SYSCOMM_MSG_PROP_VALUE, &__prop_value_msg_handler);


    debug("message handlers registered");
}