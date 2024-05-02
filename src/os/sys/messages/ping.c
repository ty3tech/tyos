#include "t3/sys/comm.h"
#include "t3/sys/messages/ping.h"
#include "t3/lib/binn/binn.h"

code_t __serialize(syscomm_msg_t *msg, serializer_t *serializer);
code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer);


syscomm_msg_def_t __msg_reg = {
    .msg_type = SYSCOMM_MSG_PING,
    .size = sizeof(syscomm_msg_ping_t),
    .serialize = &__serialize,
    .deserialize = &__deserialize,
};


code_t __serialize(syscomm_msg_t *msg, serializer_t *serializer) {
    syscomm_msg_ping_t *ping = (syscomm_msg_ping_t *)msg->impl;
    
    serializer_write(serializer, "ping_cnt", BINN_UINT32, &ping->ping_cnt, sizeof(ping->ping_cnt));

    return CODE_SUCCESS;
}


code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer) {
    syscomm_msg_ping_t *self = (syscomm_msg_ping_t *)msg;
    binn *obj = &serializer->binn;
    serializer_read(serializer, "ping_cnt", BINN_UNSIGNED_INT, &self->ping_cnt);
    msg->impl = self;
    return CODE_SUCCESS;
}

__attribute__((constructor)) void __syscomm_msg_ping_init() {
    sys_comm_msg_register(&__msg_reg);
}

void sys_comm_msg_ping_init(syscomm_msg_ping_t *self, unsigned int ping_cnt) {
    sys_comm_msg_init((syscomm_msg_t *)self, self, SYSCOMM_MSG_PING);
    self->ping_cnt = ping_cnt;
}
