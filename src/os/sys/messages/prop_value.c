#include "t3/sys/messages/prop_value.h"
#include "t3/log.h"


static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        SFIELD("prop_id", DATATYPE_UINT32, sizeof(prop_id_t)),
        SARRAY("pvalue", DATATYPE_UINT8, sizeof(byte_t)),
    },
    .count = 2,
};

static len_t __calc_size(void *impl) {
    syscomm_msg_prop_value_t *self = (syscomm_msg_prop_value_t *)impl;
    len_t size = sizeof(syscomm_msg_prop_value_t);

    if (self->pvalue != NULL) {
        prop_t *prop = prop_find(self->prop_id);
        if (prop != NULL) {
            size += datatype_get_size(prop->datatype, self->len, self->pvalue);
        } else {
            error(CODE_INVALID_ID, "invalid prop_id=%i", self->prop_id);
        }
    }

    return size;
}

static void __populate_prop_value(syscomm_msg_prop_value_t *self) {
    if (self->prop_id > 0) {
        prop_t *prop = prop_find(self->prop_id);

        if (prop == NULL) {
            char error_msg[32];
            snprintf(error_msg, sizeof(error_msg), "prop_id %d not found", self->prop_id);
            syscomm_rsp_error(&self->base, CODE_INVALID_PARAM, error_msg);
            self->pvalue = NULL;
            self->len = 0;
        } else {
            self->pvalue = prop->get_value(prop);
            __msg_fields.fields[1].type = prop->datatype;
            __msg_fields.fields[1].size = datatype_get_size(prop->datatype, 0, self->pvalue);
            if (datatype_is_float(prop->datatype) || datatype_is_int(prop->datatype)) {
                self->len = 1;
                __msg_fields.fields[1].len = 1;
            } else {
                // TODO: what other property types to implement?
                error(CODE_UNIMPLEMENTED, "syscomm_msg_prop_value: unimplemented datatype %i", prop->datatype);
                self->len = 1;
                __msg_fields.fields[1].len = 1;
            }
        }
    }
}

static serialized_fields_t *__get_fields(void *impl) {
    syscomm_msg_prop_value_t *self = (syscomm_msg_prop_value_t *)impl;
    __msg_fields.fields[0].pvalue = &self->prop_id;
    __msg_fields.fields[1].pvalue = self->pvalue;
    __populate_prop_value(self);
    
    // if (self->pvalue != NULL && self->prop_id > 0) {
    //     prop_t *prop = prop_find(self->prop_id);
    //     __msg_fields.fields[1].type = prop->datatype;
    //     __msg_fields.fields[1].size = datatype_get_size(prop->datatype, 0, self->pvalue);
    //     if (datatype_is_float(prop->datatype) || datatype_is_int(prop->datatype)) {
    //         self->len = 1;
    //     } else {
    //         // TODO: what other property types to implement?
    //         error(CODE_UNIMPLEMENTED, "syscomm_msg_prop_value: unimplemented datatype %i", prop->datatype);
    //         self->len = 1;
    //     }
    // }
    return &__msg_fields;
}

static void __reset(void *impl) {
    syscomm_msg_prop_value_t *self = (syscomm_msg_prop_value_t *)impl;
    self->prop_id = 0;
    self->len = 0;
    self->pvalue = NULL;
}

static void __dispose(void *impl) {
}

static void __on_deserialized(void *impl) {
}

runtime_info_t syscomm_msg_prop_value_runtime = {
    .type_size = sizeof(syscomm_msg_prop_value_t),
    .calc_size = &__calc_size,
    .reset = &__reset,
    .disposable = {
        .dispose = &__dispose,
    },
    .serializable = {
        .get_fields = &__get_fields,
        .on_deserialized = &__on_deserialized,
    }
};

static syscomm_msg_def_t __msg_def = {
    .name = "syscomm_msg_prop_value",
    .msg_type = &SYSCOMM_MSG_PROP_VALUE,
    .runtime = &syscomm_msg_prop_value_runtime
};

static __attribute__((constructor)) void __syscomm_msg_reg() {
    syscomm_msg_register_def(&__msg_def);
}

syscomm_msg_prop_value_t *syscomm_msg_prop_value_get_req_create(prop_id_t prop_id) {
    syscomm_msg_prop_value_t *self = talloc(sizeof(syscomm_msg_prop_value_t));
    syscomm_msg_prop_value_get_req_init(self, prop_id);
    self->base.was_allocated = true;
    return self;
}

void syscomm_msg_prop_value_get_req_init(syscomm_msg_prop_value_t *self, prop_id_t prop_id) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_PROP_VALUE);
    __reset(self);
    self->prop_id = prop_id;
}

void syscomm_msg_prop_value_set_req_init(syscomm_msg_prop_value_t *self, prop_id_t prop_id, void *pvalue, len_t len) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_PROP_VALUE);
    __reset(self);
    self->prop_id = prop_id;
    self->pvalue = pvalue;
    self->len = len;
}

void syscomm_msg_prop_value_get_rsp_init(syscomm_msg_prop_value_t *self) {
    // TODO: is it necessary to set this here? we end up setting it inside __get_fields...
    __populate_prop_value(self);

    // prop_t *prop = prop_find(self->prop_id);
    // if (prop == NULL) {
    //     char error_msg[32];
    //     snprintf(error_msg, sizeof(error_msg), "prop_id %d not found", self->prop_id);
    //     syscomm_rsp_error(&self->base, CODE_INVALID_PARAM, error_msg);
    //     self->pvalue = NULL;
    //     self->len = 0;
    // } else {
    //     self->pvalue = prop->get_value(prop);
    //     if (datatype_is_float(prop->datatype) || datatype_is_int(prop->datatype)) {
    //         self->len = 1;
    //     } else {
    //         // TODO: what other property types to implement?
    //         error(CODE_UNIMPLEMENTED, "syscomm_msg_prop_value: unimplemented datatype %i", prop->datatype);
    //         self->len = 1;
    //     }
    // }
}
