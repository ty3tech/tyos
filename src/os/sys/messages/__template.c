#include "t3/sys/messages/__template.h"


static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "TEMPLATE_FIELD", .type = DATATYPE_INT, .size = sizeof(int), .len = 1, .pvalue = NULL },
    },
    .count = 1,
};

static serialized_fields_t *__get_fields(void *msg) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)msg;
    __msg_fields.fields[0].pvalue = &self->TEMPLATE_FIELD;
    return &__msg_fields;
}

static void __dispose(void *msg) {
}

static void __on_deserialized(void *msg) {
}

runtime_info_t syscomm_msg_TEMPLATE_runtime = {
    .size = sizeof(syscomm_msg_TEMPLATE_t),
    .disposable = {
        .dispose = &__dispose,
    },
    .serializable = {
        .get_fields = &__get_fields,
        .on_deserialized = &__on_deserialized,
    }
};

static syscomm_msg_def_t __msg_def = {
    .msg_type = &SYSCOMM_MSG_TEMPLATE,
    .runtime = &syscomm_msg_TEMPLATE_runtime
};

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_register_def(&__msg_def);
}

syscomm_msg_TEMPLATE_t *sys_comm_msg_TEMPLATE_req_create(int TEMPLATE_FIELD) {
    syscomm_msg_TEMPLATE_t *self = talloc(sizeof(syscomm_msg_TEMPLATE_t));
    sys_comm_msg_TEMPLATE_req_init(self, SYSCOMM_MSG_TEMPLATE);
    return self;
}

void sys_comm_msg_TEMPLATE_req_init(syscomm_msg_TEMPLATE_t *self, int TEMPLATE_FIELD) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_TEMPLATE);
    self->TEMPLATE_FIELD = TEMPLATE_FIELD;
}

void sys_comm_msg_TEMPLATE_rsp_init(syscomm_msg_TEMPLATE_t *self, int TEMPLATE_FIELD) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_TEMPLATE);
    self->TEMPLATE_FIELD = TEMPLATE_FIELD;
}
