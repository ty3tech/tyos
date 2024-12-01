#include "t3/sys/messages/~[name]~.h"


static code_t __serialize(void *impl, serializer_t *serializer);
static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer);
static serialized_fields_t *__get_fields(syscomm_msg_t *msg);
static code_t __dispose(syscomm_msg_t *msg);


static syscomm_msg_~[name]~_t __msg_reg = {
    .msg_type = &SYSCOMM_MSG_~[^name]~,
    .size = sizeof(syscomm_msg_~[name]~_t),
    .get_fields = &__get_fields,
    .dispose = __dispose,
};

static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        ~[fields_def]~
    },
    .count = ~[fields_count]~,
};

static serialized_fields_t *__get_fields(syscomm_msg_t *msg) {
    syscomm_msg_~[name]~_t *self = msg->impl;
    ~[get_fields]~
    return &__msg_fields;
}

static code_t __dispose(syscomm_msg_t *msg) {
}

static void __syscomm_msg_reg(void*)) {
    syscomm_msg_~[name]~_t self = {0};
    syscomm_msg_register(&__msg_reg, &self);
}
STARTUP_TASK(__syscomm_msg_reg, 250, NULL)

void syscomm_msg_~[name]~_init(syscomm_msg_~[name]~_t *self~[init_args]~) {
    syscomm_msg_init(&self->base, &SYSCOMM_MSG_~[^name]~, self);
    ~[init_assign]~
}
