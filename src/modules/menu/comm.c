#include "t3/modules/menu/module.h"
#include "t3/events.h"


// static void __enum_ctrls_response(void *sender, void *args) {
//     syscomm_msg_enum_ctrls_t *msg = (syscomm_msg_enum_ctrls_t *)args;
//     if (msg->base.is_response) {
//         debug("enum ctrls response received, count=%i", msg->ctrl_info_cnt);

//     }
// }

static void *__get_props_msg_handler(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_get_props_t *msg = (syscomm_msg_get_props_t *)args;
    if (msg->base.is_response) {
        debug("get props response received, count=%i", msg->prop_count);
    }
    return NULL;
}

// syscomm_msg_get_props_t __get_props = {0};


void module_comms_init() {
    // syscomm_reg_msg_handler(SYSCOMM_MSG_ENUM_CTRLS, &__enum_ctrls_response);
    syscomm_reg_msg_handler(&SYSCOMM_MSG_GET_PROPS, &__get_props_msg_handler);
    
    syscomm_msg_get_props_t *__get_props = syscomm_msg_get_props_req_create();
    // syscomm_msg_get_props_req_init(__get_props);
    syscomm_req(&sys.comm, &__get_props->base);
}