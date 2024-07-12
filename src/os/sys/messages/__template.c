#include "t3/sys/messages/__template.h"


static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        SFIELD("TEMPLATE_FIELD", DATATYPE_UINT32, sizeof(int)),
        SARRAY("ARRAY_FIELD", DATATYPE_FLOAT64, sizeof(int)),
    },
    .count = 2,
};

static len_t __calc_size(void *impl) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)impl;
    len_t size = sizeof(syscomm_msg_TEMPLATE_t);
    int i;

    for (i = 0; i < self->TEMPLATE_FIELD; i++) {
        size += sizeof(double);
    }

    return size;
}

static serialized_fields_t *__get_fields(void *impl) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)impl;
    __msg_fields.fields[0].pvalue = &self->TEMPLATE_FIELD;
    return &__msg_fields;
}

static void *__clone(void *obj, bool deep) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)obj;
    syscomm_msg_TEMPLATE_t *clone = talloc(sizeof(syscomm_msg_TEMPLATE_t));
    *clone = *self;

    if (deep) {
        // deep copy
    }
    
    return clone;
}

static void __reset(void *impl) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)impl;
    syscomm_msg_runtime.reset(&self->base);
}

static void __dispose(void *impl) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)impl;
}

static void __on_deserialized(void *impl) {
    syscomm_msg_TEMPLATE_t *self = (syscomm_msg_TEMPLATE_t *)impl;
}

runtime_info_t syscomm_msg_TEMPLATE_runtime = {
    .type_size = sizeof(syscomm_msg_TEMPLATE_t),
    .calc_size = &__calc_size,
    .reset = &__reset,
    .clone = &__clone,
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

static void __syscomm_msg_reg() {
    syscomm_msg_register_def(&__msg_def);
}
STARTUP_TASK(__syscomm_msg_reg, 250)

syscomm_msg_TEMPLATE_t *syscomm_msg_TEMPLATE_req_create(int TEMPLATE_FIELD) {
    syscomm_msg_TEMPLATE_t *self = talloc(sizeof(syscomm_msg_TEMPLATE_t));
    syscomm_msg_TEMPLATE_req_init(self, SYSCOMM_MSG_TEMPLATE);
    self->base.was_allocated = true;
    return self;
}

void syscomm_msg_TEMPLATE_req_init(syscomm_msg_TEMPLATE_t *self, int TEMPLATE_FIELD) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_TEMPLATE);
    self->TEMPLATE_FIELD = TEMPLATE_FIELD;
}

void syscomm_msg_TEMPLATE_rsp_init(syscomm_msg_TEMPLATE_t *self, int TEMPLATE_FIELD) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_TEMPLATE);
    self->TEMPLATE_FIELD = TEMPLATE_FIELD;
}
