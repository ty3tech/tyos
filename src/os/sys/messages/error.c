#include "t3/sys/messages/error.h"
#include "t3/str.h"


#if OS_CAPS(SYS_SYSCOM)


static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        SFIELD("req_msg_id", DATATYPE_UINT32, sizeof(syscomm_msg_id_t)),
        SFIELD("error_code", DATATYPE_INT32, sizeof(code_t)),
        SARRAY("error_msg", DATATYPE_STRING, sizeof(char)),
    },
    .count = 3,
};

static len_t __calc_size(void *impl) {
    syscomm_msg_error_t *self = (syscomm_msg_error_t *)impl;
    len_t size = sizeof(syscomm_msg_error_t);

    size += strsize(self->error_msg);

    return size;
}

static serialized_fields_t *__get_fields(void *impl) {
    syscomm_msg_error_t *self = (syscomm_msg_error_t *)impl;
    __msg_fields.fields[0].pvalue = &self->req_msg_id;
    __msg_fields.fields[1].pvalue = &self->error_code;
    __msg_fields.fields[2].pvalue = &self->error_msg;
    __msg_fields.fields[2].len = self->error_msg == NULL ? 0 : strlen(self->error_msg);
    return &__msg_fields;
}

static void *__clone(void *obj, bool deep) {
    syscomm_msg_error_t *self = (syscomm_msg_error_t *)obj;
    syscomm_msg_error_t *clone = mem->alloc(sizeof(syscomm_msg_error_t));
    *clone = *self;
    clone->error_msg = mem->strdup(self->error_msg);

    if (deep) {
        // deep copy
    }
    
    return clone;
}

static void __reset(void *impl) {
    syscomm_msg_error_t *self = (syscomm_msg_error_t *)impl;
}

static void __dispose(void *impl) {
    syscomm_msg_error_t *self = (syscomm_msg_error_t *)impl;
}

static void __on_deserialized(void *impl) {
    syscomm_msg_error_t *self = (syscomm_msg_error_t *)impl;
}

runtime_info_t syscomm_msg_error_runtime = {
    .type_size = sizeof(syscomm_msg_error_t),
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
    .name = "syscomm_msg_error",
    .msg_type = &SYSCOMM_MSG_ERROR,
    .runtime = &syscomm_msg_error_runtime
};

static void __syscomm_msg_reg(void*) {
    syscomm_msg_register_def(&__msg_def);
}
STARTUP_TASK(__syscomm_msg_reg, 250, NULL)

syscomm_msg_error_t *syscomm_msg_error_req_create(syscomm_msg_id_t req_msg_id, code_t error_code, char *error_msg) {
    syscomm_msg_error_t *self = mem->alloc(sizeof(syscomm_msg_error_t));
    syscomm_msg_error_req_init(self, req_msg_id, error_code, error_msg);
    self->base.was_allocated = true;
    return self;
}

void syscomm_msg_error_req_init(syscomm_msg_error_t *self, syscomm_msg_id_t req_msg_id, code_t error_code, char *error_msg) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_ERROR);
    self->req_msg_id = req_msg_id;
    self->error_code = error_code;
    self->error_msg = error_msg;
}

#endif