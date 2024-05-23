#include "t3/sys/messages/__template.h"


static code_t __serialize(void *impl, serializer_t *serializer);
static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer);
static serialized_fields_t *__get_fields(syscomm_msg_t *msg);
static code_t __dispose(syscomm_msg_t *msg);


static syscomm_msg_def_t __msg_reg = {
    .msg_type = &SYSCOMM_MSG_TEMPLATE,
    .size = sizeof(syscomm_msg_TEMPLATE_t),
    .get_fields = &__get_fields,
    .dispose = __dispose,
};

static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "TEMPLATE_FIELD", .type = DATATYPE_INT, .size = sizeof(int), .len = 0, .pvalue = NULL },
    },
    .count = 1,
};

static serialized_fields_t *__get_fields(syscomm_msg_t *msg) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)msg;
    __msg_fields.fields[0].pvalue = &self->TEMPLATE_FIELD;
    return &__msg_fields;
}

static code_t __dispose(syscomm_msg_t *msg) {
}

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_TEMPLATE_t self = {0};
    sys_comm_msg_register(&__msg_reg, &self);
}

void sys_comm_msg_TEMPLATE_init(syscomm_msg_TEMPLATE_t *self, int TEMPLATE_FIELD) {
    sys_comm_msg_init(&self->base, SYSCOMM_MSG_TEMPLATE);
    self->TEMPLATE_FIELD = TEMPLATE_FIELD;
}
