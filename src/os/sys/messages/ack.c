#include "t3/sys/messages/ack.h"


#if OS_CAPS(SYS_SYSCOM)


static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "ack_msg_id", .type = DATATYPE_UINT32, .size = sizeof(unsigned int), .len = 1, .pvalue = NULL },
    },
    .count = 1,
};

static len_t __calc_size(void *impl) {
    syscomm_msg_ack_t *self = (syscomm_msg_ack_t *)impl;
    len_t size = sizeof(syscomm_msg_ack_t);

    return size;
}


static serialized_fields_t *__get_fields(void *msg) {
    syscomm_msg_ack_t *self = (syscomm_msg_ack_t *)msg;
    __msg_fields.fields[0].pvalue = &self->ack_msg_id;
    return &__msg_fields;
}

static void *__clone(void *obj, bool deep) {
    syscomm_msg_ack_t *self = (syscomm_msg_ack_t *)obj;
    syscomm_msg_ack_t *clone = mem->alloc(sizeof(syscomm_msg_ack_t));
    *clone = *self;

    return clone;
}

static void __reset(void *impl) {
    syscomm_msg_ack_t *self = (syscomm_msg_ack_t *)impl;
    self->ack_msg_id = 0;
}

static void __dispose(void *msg) {
}

static runtime_info_t __syscomm_msg_ack_runtime = {
    .type_size = sizeof(syscomm_msg_ack_t),
    .calc_size = &__calc_size,
    .reset = &__reset,
    .clone = &__clone,
    .disposable = {
        .dispose = &__dispose,
    },
    .serializable = {
        .get_fields = &__get_fields,
        .on_deserialized = NULL,
    }
};

static syscomm_msg_def_t __msg_def = {
    .name = "syscomm_msg_ack",
    .msg_type = &SYSCOMM_MSG_ACK,
    .runtime = &__syscomm_msg_ack_runtime
};


static volatile void __syscomm_msg_reg(void*) {
    syscomm_msg_register_def(&__msg_def);
}
STARTUP_TASK(__syscomm_msg_reg, 250, NULL)

void syscomm_msg_ack_init(syscomm_msg_ack_t *self) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_ACK);
    self->ack_msg_id = 0;
}

#endif