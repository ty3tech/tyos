#include "t3/sys/messages/ack.h"


static serialized_fields_t *__get_fields(void *msg);
static void __dispose(void *msg);


static syscomm_msg_def_t __msg_reg = {
    .msg_type = &SYSCOMM_MSG_ACK,
    .runtime = {
        .impl = NULL,
        .size = sizeof(syscomm_msg_ack_t),
        .disposable = {
            .dispose = &__dispose,
            .was_allocated = false,
        },
        .serializable = {
            .get_fields = &__get_fields,
        }
    },
};

static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "ack_msg_id", .type = DATATYPE_UINT32, .size = sizeof(unsigned int), .len = 1, .pvalue = NULL },
    },
    .count = 1,
};

static serialized_fields_t *__get_fields(void *msg) {
    syscomm_msg_ack_t *self = (syscomm_msg_ack_t *)msg;
    __msg_fields.fields[0].pvalue = &self->ack_msg_id;
    return &__msg_fields;
}

static void __dispose(void *msg) {
}

static volatile __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_register_def(&__msg_reg);
} 

void syscomm_msg_ack_init(syscomm_msg_ack_t *self) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_ACK);
    self->ack_msg_id = 0;
}
