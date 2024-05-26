#include "t3/sys/messages/ack.h"


static serialized_fields_t *__get_fields(syscomm_msg_t *msg);
static code_t __dispose(syscomm_msg_t *msg);


static syscomm_msg_def_t __msg_reg = {
    .msg_type = &SYSCOMM_MSG_ACK,
    .size = sizeof(syscomm_msg_ack_t),
    .get_fields = &__get_fields,
    .dispose = __dispose,
};

static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "ack_msg_id", .type = DATATYPE_INT, .size = sizeof(int), .len = 0, .pvalue = NULL },
    },
    .count = 1,
};

static serialized_fields_t *__get_fields(syscomm_msg_t *msg) {
    syscomm_msg_ack_t *self = (syscomm_msg_ack_t *)msg;
    __msg_fields.fields[0].pvalue = &self->ack_msg_id;
    return &__msg_fields;
}

static code_t __dispose(syscomm_msg_t *msg) {
}

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_ack_t self = {0};
    syscomm_msg_register_def(&__msg_reg, &self);
}

void syscomm_msg_ack_init(syscomm_msg_ack_t *self) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_ACK);
    self->ack_msg_id = 0;
}
