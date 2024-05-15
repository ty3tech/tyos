#include "t3/sys/messages/get_props.h"


static code_t __serialize(void *impl, serializer_t *serializer);
static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer);
static serialized_fields_t *__get_fields(syscomm_msg_t *msg);
static code_t __dispose(syscomm_msg_t *msg);


static syscomm_msg_def_t __msg_reg = {
    .msg_type = SYSCOMM_MSG_GET_PROPS,
    .size = sizeof(syscomm_msg_get_props_t),
    .serialize = &__serialize,
    .deserialize = &__deserialize,
    .get_fields = &__get_fields,
    .dispose = __dispose,
};

static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "prop_countprop_count", .type = DATATYPE_UINT, .size = sizeof(len_t), .len = 0, .pvalue = NULL },
        { .name = "props", .type = DATATYPE_OBJECT, .size = sizeof(prop_t), .len = 0, .pvalue = NULL },
    },
    .count = 2,
};

static code_t __serialize(void *impl, serializer_t *serializer) {
    syscomm_msg_get_props_t *self = impl;
    
    serializer_write(serializer, "prop_count", DATATYPE_UINT, &self->prop_count, sizeof(self->prop_count));
    serializer_write(serializer, "props", DATATYPE_OBJECT, &self->props, sizeof(self->props) * self->prop_count);

    return CODE_SUCCESS;
}


static code_t __deserialize(syscomm_msg_t *msg, serializer_t *serializer) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t*)msg;
    serializer_read(serializer, "prop_count", DATATYPE_UINT, &self->prop_count);
    serializer_read(serializer, "props", DATATYPE_OBJECT, &self->props);
    msg->impl = self;
    return CODE_SUCCESS;
}

static serialized_fields_t *__get_fields(syscomm_msg_t *msg) {
    syscomm_msg_get_props_t *self = msg->impl;
    __msg_fields.fields[0].pvalue = &self->prop_count;
    __msg_fields.fields[1].pvalue = &self->props;
    return &__msg_fields;
}

static code_t __dispose(syscomm_msg_t *msg) {
}

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_get_props_t self = {0};
    sys_comm_msg_register(&__msg_reg, &self);
}

void sys_comm_msg_get_props_req(syscomm_msg_get_props_t *self) {
    self->prop_count = 0;
    self->props = NULL;
}

void sys_comm_msg_get_props_rsp(syscomm_msg_get_props_t *self, int group_cnt, 
    prop_group_t *groups, int prop_cnt, prop_t *props) {
    sys_comm_msg_init(&self->base, SYSCOMM_MSG_GET_PROPS, self);
    self->group_count = group_cnt;
    self->groups = groups;
    self->prop_count = prop_cnt;
    self->props = props;
}
