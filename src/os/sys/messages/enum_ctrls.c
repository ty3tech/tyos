#include "t3/sys/messages/enum_ctrls.h"



static code_t __serialize(void *impl, serializer_t *serializer);
static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer);
static serialized_fields_t *__get_fields(syscomm_msg_t *msg);
static code_t __dispose(syscomm_msg_t *msg);

static syscomm_msg_def_t __msg_reg = {
    .msg_type = &SYSCOMM_MSG_ENUM_CTRLS,
    .size = sizeof(syscomm_msg_enum_ctrls_t),
    .serialize = &__serialize,
    .deserialize = &__deserialize,
    .get_fields = &__get_fields,
    .dispose = __dispose,
};

static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "ctrl_info_cnt", .type = DATATYPE_INT, .size = sizeof(int), .len = 0, .pvalue = NULL },
        { .name = "ctrl_info", .type = DATATYPE_OBJECT, .size = sizeof(ctrl_info_t), .len = 0, .pvalue = NULL },
    },
    .count = 1,
};

static code_t __serialize(void *impl, serializer_t *serializer) {
    syscomm_msg_enum_ctrls_t *self = impl;
    
    serializer_write(serializer, "ctrl_info_cnt", DATATYPE_UINT16, &self->ctrl_info_cnt, sizeof(self->ctrl_info_cnt));
    serializer_write(serializer, "ctrl_info", DATATYPE_OBJECT, &self->ctrl_info, sizeof(self->ctrl_info) * self->ctrl_info_cnt);

    return CODE_SUCCESS;
}


static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer) {
    syscomm_msg_enum_ctrls_t *self = (syscomm_msg_enum_ctrls_t*)msg;
    serializer_read(serializer, "ctrl_info_cnt", DATATYPE_UINT16, &self->ctrl_info_cnt);
    serializer_read(serializer, "ctrl_info", DATATYPE_OBJECT, &self->ctrl_info);
    msg->impl = self;
    return CODE_SUCCESS;
}

static serialized_fields_t *__get_fields(syscomm_msg_t *msg) {
    syscomm_msg_enum_ctrls_t *self = msg->impl;
    __msg_fields.fields[0].pvalue = &self->ctrl_info_cnt;
    __msg_fields.fields[1].pvalue = &self->ctrl_info;
    __msg_fields.fields[1].len = self->ctrl_info_cnt;
    return &__msg_fields;
}

static code_t __dispose(syscomm_msg_t *msg) {
}

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_enum_ctrls_t self = {0};
    sys_comm_msg_register(&__msg_reg, &self);
}

void sys_comm_msg_enum_ctrls_init(syscomm_msg_enum_ctrls_t *self, 
    ctrl_id_t ctrl_info_cnt, ctrl_info_t *fields) {
    sys_comm_msg_init(&self->base, &SYSCOMM_MSG_ENUM_CTRLS, self);
    self->ctrl_info_cnt = ctrl_info_cnt;
    self->ctrl_info = fields;
}
