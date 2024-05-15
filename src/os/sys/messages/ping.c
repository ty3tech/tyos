#include "t3/sys/comm.h"
#include "t3/sys/messages/ping.h"
#include "t3/lib/binn/binn.h"


static code_t __serialize(void *impl, serializer_t *serializer);
static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer);
static serialized_fields_t *__get_fields(syscomm_msg_t *msg);


static syscomm_msg_def_t __msg_reg = {
    .msg_type = &SYSCOMM_MSG_PING,
    .size = sizeof(syscomm_msg_ping_t),
    .serialize = &__serialize,
    .deserialize = &__deserialize,
    .get_fields = &__get_fields,
    .dispose = NULL,
};

static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "ping_cnt", .type = DATATYPE_UINT32, .size = sizeof(unsigned int), .len = 0, .pvalue = NULL },
    },
    .count = 1,
};

static code_t __serialize(void *impl, serializer_t *serializer) {
    syscomm_msg_ping_t *ping = (syscomm_msg_ping_t *)impl;
    
    serializer_write(serializer, "ping_cnt", BINN_UINT32, &ping->ping_cnt, sizeof(ping->ping_cnt));

    return CODE_SUCCESS;
}


static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer) {
    syscomm_msg_ping_t *self = (syscomm_msg_ping_t *)msg;
    serializer_read(serializer, "ping_cnt", BINN_UNSIGNED_INT, &self->ping_cnt);
    msg->impl = self;
    return CODE_SUCCESS;
}

static serialized_fields_t *__get_fields(syscomm_msg_t *msg) {
    syscomm_msg_ping_t *self = (syscomm_msg_ping_t *)msg->impl;
    __msg_fields.fields[0].pvalue = &self->ping_cnt;
    return &__msg_fields;
}

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_ping_t ping = {0};
    sys_comm_msg_register(&__msg_reg, &ping);
}

void sys_comm_msg_ping_init(syscomm_msg_ping_t *self, unsigned int ping_cnt) {
    sys_comm_msg_init(&self->base, &SYSCOMM_MSG_PING, self);
    self->ping_cnt = ping_cnt;
}
