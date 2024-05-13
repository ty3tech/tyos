#include "t3/modules/digihell/module.h"

#define CONTROL_COUNT 4

// typedef struct {
//     ctrl_id_t ctrl_id;
//     ctrl_type_t ctrl_type;
//     bool can_bind;
//     bool can_read;
//     bool can_write;
//     bool can_subscribe;
// } ctrl_info_t;

static void __enum_controls(void *sender, void *args) {
    syscomm_msg_enum_ctrls_t *msg = args;
    
    if (!msg->base.is_response) {
        msg->base.is_response = true;
        msg->ctrl_info_cnt = CONTROL_COUNT;
        ctrl_info_t info[] = {
            {
                .ctrl_id = mod.rot1.base.id,
                .ctrl_type = CTRL_TYPE_ROT
            }, {
                .ctrl_id = mod.pot1.base.id,
                .ctrl_type = CTRL_TYPE_POT
            }, {
                .ctrl_id = mod.pot2.base.id,
                .ctrl_type = CTRL_TYPE_POT
            }, {
                .ctrl_id = mod.pot3.base.id,
                .ctrl_type = CTRL_TYPE_POT
            }
        };
        msg->ctrl_info = info;
        sys_comm_send(&sys.comm, &msg->base);
    }
}


void initialize_comm() {
    sys_comm_handle_msg(SYSCOMM_MSG_ENUM_CTRLS, &__enum_controls);
    
}