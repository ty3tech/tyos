#include "t3/sys/messages/get_props.h"


static serialized_fields_t *__get_fields(void *impl);
static void __dispose(void *impl);


static syscomm_msg_def_t __msg_reg = {
    .msg_type = &SYSCOMM_MSG_GET_PROPS,
    .runtime = {
        .impl = NULL,
        .size = sizeof(syscomm_msg_get_props_t),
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
        { .name = "group_count", .type = DATATYPE_LEN32, .size = sizeof(len_t), .len = 1, .pvalue = NULL },
        { .name = "groups", .type = DATATYPE_OBJECT, .size = sizeof(prop_group_t), .len = 0, .pvalue = NULL, },
        { .name = "prop_count", .type = DATATYPE_LEN32, .size = sizeof(len_t), .len = 1, .pvalue = NULL },
        { .name = "props", .type = DATATYPE_OBJECT, .size = sizeof(prop_t), .len = 0, .pvalue = NULL },
    },
    .count = 4,
};

static serialized_fields_t *__get_fields(void *impl) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)impl;
    __msg_fields.fields[0].pvalue = &self->group_count;
    __msg_fields.fields[1].pvalue = &self->groups;
    __msg_fields.fields[1].len = self->group_count;
    __msg_fields.fields[1].serializable = &prop_group_serializable;
    __msg_fields.fields[2].pvalue = &self->prop_count;
    __msg_fields.fields[3].pvalue = &self->props;
    __msg_fields.fields[3].len = self->prop_count;
    return &__msg_fields;
}

static void __dispose(void *impl) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)impl;
    for (int i = 0; i < self->group_count; i++) {
        self->groups[i].serializable->dispose(&self->groups[i]);
    }
    
    tfree(self->groups, sizeof(prop_group_t) * self->group_count);
    // tfree(self->props, sizeof(prop_t) * self->prop_count);
}

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_register_def(&__msg_reg);
}

void sys_comm_msg_get_props_req(syscomm_msg_get_props_t *self) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_GET_PROPS);
    self->group_count = 0;
    self->groups = NULL;
    self->prop_count = 0;
    self->props = NULL;
}

void sys_comm_msg_get_props_rsp(syscomm_msg_get_props_t *self) {
    // syscomm_msg_init(&self->base, SYSCOMM_MSG_GET_PROPS);
    int i, f;

    prop_group_t **groups = prop_group_all(&self->group_count);
    self->groups = talloc(sizeof(prop_group_t) * self->group_count);
    for (i = 0; i < self->group_count; i++) {
        memcpy(&self->groups[i], groups[i], sizeof(prop_group_t));
        self->groups[i].serializable->impl = &self->groups[i];
        self->groups[i].serializable->was_allocated = true;

        // for (f = 0; f < self->groups[i].prop_count; f++) {
        //     memcpy(self->groups, groups, sizeof(prop_group_t) * self->group_count);
        //     self->groups[i].props[f]->serializable->impl = &self->groups[i].props[f];
        //     self->groups[i].props[f]->serializable->was_allocated = true;

        // }
    }

    prop_t **props = prop_all(&self->prop_count);
    self->props = talloc(sizeof(prop_t) * self->prop_count);
    for (i = 0; i < self->prop_count; i++) {
        memcpy(&self->props[i], props[i], sizeof(prop_t));
        self->props[i].serializable->impl = &self->props[i];
        self->props[i].serializable->was_allocated = true;
    }
}
