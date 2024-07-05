#include "t3/sys/messages/get_props.h"



static serialized_fields_t __msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "group_count", .type = DATATYPE_LEN32, .size = sizeof(len_t), .len = 1, .pvalue = NULL },
        { .name = "groups", .type = DATATYPE_OBJECT, .size = sizeof(prop_group_t), .len = 0, .pvalue = NULL, },
        { .name = "prop_count", .type = DATATYPE_LEN32, .size = sizeof(len_t), .len = 1, .pvalue = NULL },
        { .name = "props", .type = DATATYPE_OBJECT, .size = sizeof(prop_t), .len = 0, .pvalue = NULL },
    },
    .count = 4,
};

static len_t __calc_size(void *impl) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)impl;
    len_t size = sizeof(syscomm_msg_get_props_t);
    int i;

    for (i = 0; i < self->group_count; i++) {
        size += prop_group_runtime.calc_size(&self->groups[i]);
    }
    for (i = 0; i < self->prop_count; i++) {
        size += prop_runtime.calc_size(&self->props[i]);
    }

    return size;
}

static serialized_fields_t *__get_fields(void *impl) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)impl;
    __msg_fields.fields[0].pvalue = &self->group_count;
    __msg_fields.fields[1].pvalue = &self->groups;
    __msg_fields.fields[1].len = self->group_count;
    runtime_obj_reinit(&__msg_fields.fields[1].runtime_obj, &prop_group_runtime, &self->groups, true);
    __msg_fields.fields[2].pvalue = &self->prop_count;
    __msg_fields.fields[3].pvalue = &self->props;
    __msg_fields.fields[3].len = self->prop_count;
    runtime_obj_reinit(&__msg_fields.fields[3].runtime_obj, &prop_runtime, &self->props, true);

    return &__msg_fields;
}

static void __dispose(void *impl) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)impl;
    int i;
    
    for (i = 0; i < self->group_count; i++) {
        prop_group_runtime.disposable.dispose(&self->groups[i]);
        // if (self->groups[i].prop_count > 0 && self->groups[i].props != NULL && *self->groups[i].props != NULL) {
        //     tfree(self->groups[i].props, sizeof(prop_t*) * self->groups[i].prop_count);
        // }
    }

    for (i = 0; i < self->prop_count; i++) {
        prop_runtime.disposable.dispose(&self->props[i]);
    }
    
    if (self->groups != NULL) {
        tfree(self->groups);
    }
    if (self-> props != NULL) {
        tfree(self->props);
    }
}

static void *__clone(void *obj, bool deep) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)obj;
    syscomm_msg_get_props_t *clone = talloc(sizeof(syscomm_msg_get_props_t));
    *clone = *self;
    
    // if (deep) {
    //     int i;
    //     clone->groups = talloc(sizeof(prop_group_t) * clone->group_count);
    //     for (i = 0; i < clone->group_count; i++) {
    //         clone->groups[i] = prop_group_runtime.clone(&self->groups[i], deep);
    //     }

    //     clone->props = talloc(sizeof(prop_t) * clone->prop_count);
    //     for (i = 0; i < clone->prop_count; i++) {
    //         clone->props[i] = *self->props[i].serializable->clone(&self->props[i], deep);
    //     }
    // }

    return clone;
}

static void __reset(void *impl) {
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)impl;
    self->group_count = 0;
    self->groups = NULL;
    self->prop_count = 0;
    self->props = NULL;
}

static void __on_deserialized(void *impl) {
    // TODO: necessary?
    syscomm_msg_get_props_t *self = (syscomm_msg_get_props_t *)impl;
    int i, f;

    for (i = 0; i < self->group_count; i++) {
        self->groups[i].props = talloc(sizeof(prop_t*) * self->groups[i].prop_count);
        int ig = 0;
        for (f = 0; f < self->prop_count; f++) {
            if (self->props[f].group_id == self->groups[i].id) {
                self->groups[i].props[ig++] = &self->props[f];
            }
        }
    }
}

runtime_info_t syscomm_msg_get_props_runtime = {
    .type_size = sizeof(syscomm_msg_get_props_t),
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
    .name = "syscomm_msg_get_props",
    .msg_type = &SYSCOMM_MSG_GET_PROPS,
    .runtime = &syscomm_msg_get_props_runtime
};


static void __syscomm_msg_reg() {
    syscomm_msg_register_def(&__msg_def);
}
STARTUP_TASK(__syscomm_msg_reg, 250)

syscomm_msg_get_props_t *syscomm_msg_get_props_req_create() {
    syscomm_msg_get_props_t *self = talloc(sizeof(syscomm_msg_get_props_t));
    syscomm_msg_get_props_req_init(self);
    self->base.was_allocated = true;
    return self;
}

void syscomm_msg_get_props_req_init(syscomm_msg_get_props_t *self) {
    syscomm_msg_init(&self->base, SYSCOMM_MSG_GET_PROPS);
    self->group_count = 0;
    self->groups = NULL;
    self->prop_count = 0;
    self->props = NULL;
}

void syscomm_msg_get_props_rsp(syscomm_msg_get_props_t *self) {
    // syscomm_msg_init(&self->base, SYSCOMM_MSG_GET_PROPS);
    int i, f;

    prop_group_t **groups = prop_group_all(&self->group_count);
    self->groups = talloc(sizeof(prop_group_t) * self->group_count);
    for (i = 0; i < self->group_count; i++) {
        prop_group_runtime.copy(&self->groups[i], groups[i], true);
        // memcpy(&self->groups[i], groups[i], sizeof(prop_group_t));
        // self->groups[i].name = strclone(groups[i]->name);
        // self->groups[i].props = NULL;
        // self->groups[i].serializable->impl = &self->groups[i];
        // self->groups[i].serializable->was_allocated = true;

        // for (f = 0; f < self->groups[i].prop_count; f++) {
        //     memcpy(self->groups, groups, sizeof(prop_group_t) * self->group_count);
        //     self->groups[i].props[f]->serializable->impl = &self->groups[i].props[f];
        //     self->groups[i].props[f]->serializable->was_allocated = true;

        // }
    }

    prop_t **props = prop_all(&self->prop_count);
    self->props = talloc(sizeof(prop_t) * self->prop_count);
    for (i = 0; i < self->prop_count; i++) {
        prop_runtime.copy(&self->props[i], props[i], true);
        // memcpy(&self->props[i], props[i], sizeof(prop_t));
        // self->props[i].name = strclone(props[i]->name);
        // self->props[i].description = strclone(props[i]->description);
        // self->props[i].impl = NULL;
        // self->props[i].serializable->was_allocated = true;
    }
}
