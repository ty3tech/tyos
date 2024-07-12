#include "t3/sys/comm.h"
#include "t3/sys/messages/ping.h"


static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "ping_cnt", .type = DATATYPE_UINT32, .size = sizeof(unsigned int), .len = 1, .pvalue = NULL },
    },
    .count = 1,
};

static len_t __calc_size(void *impl) {
    syscomm_msg_ping_t *self = (syscomm_msg_ping_t *)impl;
    len_t size = sizeof(syscomm_msg_ping_t);

    return size;
}

static serialized_fields_t *__get_fields(void *msg) {
    syscomm_msg_ping_t *self = (syscomm_msg_ping_t *)msg;
    __msg_fields.fields[0].pvalue = &self->ping_cnt;
    return &__msg_fields;
}

static void *__clone(void *obj, bool deep) {
    syscomm_msg_ping_t *self = (syscomm_msg_ping_t *)obj;
    syscomm_msg_ping_t *clone = talloc(sizeof(syscomm_msg_ping_t));
    *clone = *self;

    return clone;
}

static void __reset(void *impl) {
    syscomm_msg_ping_t *self = (syscomm_msg_ping_t *)impl;
    syscomm_msg_runtime.reset(&self->base);
    self->ping_cnt = 0;
}

static void __dispose(void *msg) {
}

runtime_info_t syscomm_msg_ping_runtime = {
    .type_size = sizeof(syscomm_msg_ping_t),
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
    .name = "syscomm_msg_ping",
    .msg_type = &SYSCOMM_MSG_PING,
    .runtime = &syscomm_msg_ping_runtime
};


static void __syscomm_msg_reg() {
    syscomm_msg_register_def(&__msg_def);
}
STARTUP_TASK(__syscomm_msg_reg, 250)

void syscomm_msg_ping_init(syscomm_msg_ping_t *self, unsigned int ping_cnt) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_PING);
    self->ping_cnt = ping_cnt;
}
