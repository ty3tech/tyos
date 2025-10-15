#include "t3/sys/messages/prop_value.h"
#include "t3/core/log.h"


#if OS_CAPS_AND(SYS_SYSCOM, CORE_PROPS)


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

static void *__clone_value(prop_t *prop, void *src_value, len_t len) {
    if (prop == NULL || src_value == NULL || len == 0) {
        return NULL;
    }
    len_t size = datatype_get_size(prop->datatype, 0, src_value) * len;
    if (size > 0) {
        void *value = mem->alloc(size);
        memcpy(value, src_value, size);
        return value;
    } else {
        error(CODE_INVALID_SIZE, "prop_id=%i, calculated size=0", prop->id);
        return NULL;
    }
}

static void __populate_prop_value(syscomm_msg_prop_value_t *self, bool alloc) {
    if (self->prop_id > 0) {
        prop_t *prop = NULL;
        void *pvalue = NULL;
        
        if (self->is_ext) {
            ext_prop_t *ext = prop_find_ext(self->prop_id);
            prop = ext->prop;
            pvalue = ext->pvalue;
        } else {
            prop = prop_find(self->prop_id);
            pvalue = prop->get_value(prop);
        }

        if (prop == NULL) {
            char error_msg[32];
            snprintf(error_msg, sizeof(error_msg), "prop_id %d not found", self->prop_id);
            syscomm_rsp_error(&self->base, CODE_INVALID_PARAM, error_msg);
            self->pvalue = NULL;
            self->len = 0;
        } else {
            if (alloc) {
                self->pvalue = __clone_value(prop, pvalue, self->len);
            } else {
                self->pvalue = pvalue;
            }
            __msg_fields.fields[1].type = prop->datatype;
            __msg_fields.fields[1].size = datatype_get_size(prop->datatype, 0, self->pvalue);
            if (datatype_is_decimal(prop->datatype) || datatype_is_int(prop->datatype)) {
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
    __populate_prop_value(self, self->base.was_allocated);
    __msg_fields.fields[1].pvalue = self->pvalue;
    
    // if (self->pvalue != NULL && self->prop_id > 0) {
    //     prop_t *prop = prop_find(self->prop_id);
    //     __msg_fields.fields[1].type = prop->datatype;
    //     __msg_fields.fields[1].size = datatype_get_size(prop->datatype, 0, self->pvalue);
    //     if (datatype_is_decimal(prop->datatype) || datatype_is_int(prop->datatype)) {
    //         self->len = 1;
    //     } else {
    //         // TODO: what other property types to implement?
    //         error(CODE_UNIMPLEMENTED, "syscomm_msg_prop_value: unimplemented datatype %i", prop->datatype);
    //         self->len = 1;
    //     }
    // }
    return &__msg_fields;
}

static void __copy(void *dest, void *obj, bool deep) {
    syscomm_msg_prop_value_t *self = (syscomm_msg_prop_value_t *)obj;
    syscomm_msg_prop_value_t *clone = dest;
    *clone = *self;

    if (self->pvalue != NULL) {
        prop_t *prop = prop_find(self->prop_id);

        if (prop != NULL) {
            clone->pvalue = __clone_value(prop, self->pvalue, self->len);
        }
    }
}

static void *__clone(void *obj, bool deep) {
    syscomm_msg_prop_value_t *clone = mem->alloc(sizeof(syscomm_msg_prop_value_t));
    __copy(clone, obj, deep);
    clone->base.was_allocated = true;
    return clone;
}

static void __reset(void *impl) {
    syscomm_msg_prop_value_t *self = (syscomm_msg_prop_value_t *)impl;
    self->prop_id = 0;
    self->len = 0;
    self->pvalue = NULL;
}

static void __dispose(void *impl) {
    syscomm_msg_prop_value_t *self = (syscomm_msg_prop_value_t *)impl;
    if (self->pvalue != NULL) {
        prop_t *prop = prop_find(self->prop_id);

        if (prop != NULL) {
            len_t size = datatype_get_size(prop->datatype, self->len, self->pvalue) * self->len;
            mem->free(self->pvalue);
        } else {
            // best guess at size?
            mem->free(self->pvalue);
        }
    }
}

static void __on_deserialized(void *impl) {
}

runtime_info_t syscomm_msg_prop_value_runtime = {
    .type_size = sizeof(syscomm_msg_prop_value_t),
    .calc_size = &__calc_size,
    .reset = &__reset,
    .copy = &__copy,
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
    .name = "syscomm_msg_prop_value",
    .msg_type = &SYSCOMM_MSG_PROP_VALUE,
    .runtime = &syscomm_msg_prop_value_runtime
};

static void __syscomm_msg_reg(void*) {
    syscomm_msg_register_def(&__msg_def);
}
STARTUP_TASK(__syscomm_msg_reg, 250, NULL)

syscomm_msg_prop_value_t *syscomm_msg_prop_value_get_req_create(prop_id_t prop_id) {
    syscomm_msg_prop_value_t *self = mem->alloc(sizeof(syscomm_msg_prop_value_t));
    syscomm_msg_prop_value_get_req_init(self, prop_id);
    self->base.was_allocated = true;
    return self;
}

void syscomm_msg_prop_value_get_req_init(syscomm_msg_prop_value_t *self, prop_id_t prop_id) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_PROP_VALUE);
    __reset(self);
    self->prop_id = prop_id;
    self->is_ext = true;
}

void syscomm_msg_prop_value_set_req_init(syscomm_msg_prop_value_t *self, prop_id_t prop_id, void *pvalue, len_t len) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_PROP_VALUE);
    __reset(self);
    self->prop_id = prop_id;
    self->pvalue = pvalue;
    self->len = len;
    self->is_ext = true;
}

syscomm_msg_prop_value_t *syscomm_msg_prop_value_get_rsp_create(syscomm_msg_prop_value_t *req) {
    syscomm_msg_prop_value_t *self = __clone(req, false);
    syscomm_msg_prop_value_get_rsp_init(self);
    self->base.was_allocated = true;
    self->is_ext = false;
    return self;
}

void syscomm_msg_prop_value_get_rsp_init(syscomm_msg_prop_value_t *self) {
    // TODO: is it necessary to set this here? we end up setting it inside __get_fields...
    __populate_prop_value(self, true);

    // prop_t *prop = prop_find(self->prop_id);
    // if (prop == NULL) {
    //     char error_msg[32];
    //     snprintf(error_msg, sizeof(error_msg), "prop_id %d not found", self->prop_id);
    //     syscomm_rsp_error(&self->base, CODE_INVALID_PARAM, error_msg);
    //     self->pvalue = NULL;
    //     self->len = 0;
    // } else {
    //     self->pvalue = prop->get_value(prop);
    //     if (datatype_is_decimal(prop->datatype) || datatype_is_int(prop->datatype)) {
    //         self->len = 1;
    //     } else {
    //         // TODO: what other property types to implement?
    //         error(CODE_UNIMPLEMENTED, "syscomm_msg_prop_value: unimplemented datatype %i", prop->datatype);
    //         self->len = 1;
    //     }
    // }
}

#endif
