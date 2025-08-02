#include "t3/props.h"
#include "t3/math.h"
#include "t3/core/log.h"
#include "t3/containers/hashtable.h"


#if OS_CAPS(CORE_PROPS)


prop_group_t def_prop_grp = {
    .id = PROP_GROUP_DEF_ID,
    .name = "default",
    .prop_count = 0,
    .props = NULL
};

static void *__prop_getter_default(prop_t *self) {
    if (self->pvalue == NULL) {
        error(CODE_NULL_REF, "__prop_getter_default: prop %s has no pvalue set", self->name);
    } else if (has_flags(self->actions, PROP_ACTION_READ)) {
        if (datatype_is_scalar(self->datatype)) {
            // TODO: can we return the value directly? or does it need to be cast on the calling side?
            return self->pvalue;
        } else {
            return self->pvalue;
        }
    } else {
        error(CODE_ACCESS_DENIED, "prop %s is not readable", self->name);
    }
    return NULL;
}

static code_t __prop_setter_default(prop_t *self, void *value, len_t len) {
    if (self->pvalue == NULL) {
        return error(CODE_NULL_REF, "__prop_setter_default: prop %s has no pvalue set", self->name);
    } else if (has_flags(self->actions, PROP_ACTION_WRITE)) {
        if (datatype_is_scalar(self->datatype)) {
            memcpy(self->pvalue, value, len);
        } else {
            self->pvalue = value;
        }
        return CODE_SUCCESS;
    } else {
        return error(CODE_ACCESS_DENIED, "prop %s is not writable", self->name);
    }
}

prop_getter_t prop_getter_default = &__prop_getter_default;
prop_setter_t prop_setter_default = &__prop_setter_default;

// TODO: create a struct "id_gen" to handle id creation, thread safety, etc. to use here and in controls, etc.
static idgen_t __idgen = {0};
// TODO: does it make sense to have a hashtable of prop groups? or just use an array?
hashtable_t __groups = {0};
hashtable_t __props = {0};
hashtable_t *__ext_props = NULL;
hashtable_t *__ext_groups = NULL;

static prop_id_t __get_id() {
    if (__idgen.__next_id < 2) {
        // 1 is reserved for default group
        idgen_init(&__idgen, 2);
    }
    return idgen_next(&__idgen);
}


static void __verify_hashtable(hashtable_t *hash, len_t obj_size) {
    if (!hashtable_is_initialized(hash)) {
        hashtable_config_t config = HASHTABLE_CONFIG();
        config.key_type = HASHTABLE_KEY_INT;
        config.key_size = sizeof(prop_id_t);
        config.init_capacity = 10;
        try(hashtable_init(hash, &config));
    }
}

static void __verify_ext_hashtable(hashtable_t **hash, len_t obj_size) {
    if (hash != NULL) {
        if (!hashtable_is_initialized(*hash)) {
            hashtable_config_t config = HASHTABLE_CONFIG();
            config.key_type = HASHTABLE_KEY_INT;
            config.key_size = sizeof(prop_id_t);
            config.init_capacity = 10;
            *hash = hashtable_create(&config);

            if (*hash == NULL) {
                error(CODE_ALLOC_FAIL, "failed to create hashtable for ext props");
            }
        }
    }
}

static void __prop_copy(void *dest, void *src, bool deep) {
    prop_t *self = (prop_t *)src;
    prop_t *clone = dest;
    *clone = *self;
    clone->name = mem->strdup(self->name);
    clone->description = mem->strdup(self->description);
}

static void *__prop_clone(void *obj, bool deep) {
    prop_t *clone = mem->alloc(sizeof(prop_t));
    __prop_copy(clone, obj, deep);
    return clone;
}

static void __prop_dispose(void *impl) {
    prop_dispose((prop_t *)impl);
}

static void __prop_reset(void *impl) {
    prop_t *self = (prop_t *)impl;
    self->id = 0;
    self->group_id = 0;
    self->name = NULL;
    self->description = NULL;
    self->datatype = DATATYPE_NULL;
    self->actions = PROP_ACTION_NONE;
    self->impl = NULL;
    self->is_ext = false;
}

static len_t __prop_group_calc_size(void *impl) {
    prop_group_t *self = (prop_group_t *)impl;
    len_t size = sizeof(prop_group_t);

    size += strsize(self->name);

    return size;
}


static void __prop_group_dispose(void *impl) {
    prop_group_dispose((prop_group_t *)impl);
}

static void __prop_group_copy(void *dest, void *src, bool deep) {
    prop_group_t *self = (prop_group_t *)src;
    prop_group_t *clone = dest;
    *clone = *self;
    // memcpy(clone, self, sizeof(prop_t));
    clone->name = mem->strdup(self->name);
}

static void *__prop_group_clone(void *obj, bool deep) {
    prop_group_t *clone = mem->alloc(sizeof(prop_group_t));
    __prop_group_copy(clone, obj, deep);
    return clone;
}

static void __prop_group_reset(void *impl) {
    prop_group_t *self = (prop_group_t *)impl;
    self->id = 0;
    self->name = NULL;
    self->prop_count = 0;
    self->props = NULL;
    self->impl = NULL;
}

#if OS_CAPS(CORE_SERIALIZATION)

static serialized_fields_t __prop_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "id", .type = DATATYPE_UINT32, .size = sizeof(prop_id_t), .len = 1, .pvalue = NULL },
        { .name = "group_id", .type = DATATYPE_UINT32, .size = sizeof(prop_id_t), .len = 1, .pvalue = NULL },
        { .name = "name", .type = DATATYPE_STRING, .size = sizeof(char), .len = 0, .pvalue = NULL },
        { .name = "description", .type = DATATYPE_STRING, .size = sizeof(char), .len = 0, .pvalue = NULL },
        { .name = "datatype", .type = DATATYPE_UINT8, .size = sizeof(datatype_t), .len = 1, .pvalue = NULL },
        { .name = "actions", .type = DATATYPE_UINT8, .size = sizeof(prop_action_t), .len = 1, .pvalue = NULL },
    },
    .count = 6,
};

static len_t __prop_calc_size(void *impl) {
    prop_t *self = (prop_t *)impl;
    len_t size = sizeof(prop_t);

    size += strsize(self->name);
    size += strsize(self->description);

    return size;
}

static serialized_fields_t *__prop_get_fields(void *impl) {
    prop_t *self = (prop_t *)impl;
    __prop_fields.fields[0].pvalue = &self->id;
    __prop_fields.fields[1].pvalue = &self->group_id;
    __prop_fields.fields[2].pvalue = self->name;
    __prop_fields.fields[3].pvalue = self->description;
    __prop_fields.fields[4].pvalue = &self->datatype;
    __prop_fields.fields[5].pvalue = &self->actions;
    if (self->id == 0) {
        __prop_fields.fields[2].len = 0;
        __prop_fields.fields[3].len = 0;
    } else {
        __prop_fields.fields[2].len = strlen(self->name);
        __prop_fields.fields[3].len = strlen(self->description);
    }
    return &__prop_fields;
}

runtime_info_t prop_runtime = {
    .type_size = sizeof(prop_t),
    .calc_size = &__prop_calc_size,
    .reset = &__prop_reset,
    .copy = &__prop_copy,
    .clone = &__prop_clone,
    .serializable = {
        .get_fields = &__prop_get_fields,
        .on_deserialized = NULL,
    },
    .disposable = {
        .dispose = &__prop_dispose,
    }
};


static serialized_fields_t __prop_group_fields = {
    .fields = (serialized_field_t[]) {
        SFIELD("id", DATATYPE_UINT32, sizeof(prop_id_t)),
        SARRAY("name", DATATYPE_STRING, sizeof(char)),
        SFIELD("prop_count", DATATYPE_UINT32, sizeof(len_t)),
        // SFIELD("prop_count", DATATYPE_LEN32, sizeof(len_t), 1),
        // SFIELD("props", DATATYPE_OBJECT, sizeof(prop_id_t), 0),
    },
    .count = 3,
};


static serialized_fields_t *__prop_group_get_fields(void *impl) {
    prop_group_t *self = (prop_group_t *)impl;
    __prop_group_fields.fields[0].pvalue = &self->id;
    __prop_group_fields.fields[1].pvalue = self->name;
    __prop_group_fields.fields[2].pvalue = &self->prop_count;
    if (self->id == 0) {
        __prop_group_fields.fields[1].len = 0;
    } else {
        __prop_group_fields.fields[1].len = strlen(self->name);
    }
    // __prop_group_fields.fields[3].pvalue = &self->props;
    // __prop_group_fields.fields[3].len = self->prop_count;
    // __prop_group_fields.fields[3].runtime_obj = runtime_obj_create(&prop_group_runtime, impl, false);
    return &__prop_group_fields;
}

runtime_info_t prop_group_runtime = {
    .type_size = sizeof(prop_group_t),
    .calc_size = &__prop_group_calc_size,
    .reset = &__prop_group_reset,
    .copy = &__prop_group_copy,
    .clone = &__prop_group_clone,

    .serializable = {
        .get_fields = &__prop_group_get_fields,
        .on_deserialized = NULL,
    },
    .disposable = {
        .dispose = &__prop_group_dispose,
    }
};

#endif





/********* PROPS *********/
prop_group_t *prop_group_create(char *name, void *impl) {
    prop_group_t *self = mem->alloc(sizeof(prop_group_t));
    prop_group_init(self, name, impl);
    return self;
}


void prop_group_init(prop_group_t *self, char *name, void *impl) {
    __prop_group_reset(self);
    
    self->name = mem->strdup(name);
    self->id = __get_id();
    self->impl = impl;

    __verify_hashtable(&__groups, sizeof(prop_group_t));

    hashtable_insert(&__groups, &self->id, self);
}

code_t prop_group_add_prop(prop_group_t *self, prop_t *prop) {
    void *result = mem->realloc(self->props, sizeof(prop_t*) * self->prop_count + 1);

    if (result != NULL) {
        self->props[self->prop_count] = prop;
        self->prop_count++;
        prop->group_id = self->id;
    } else {
        return error(CODE_ALLOC_FAIL, "failed to alloc for prop_t");
    }
    return CODE_SUCCESS;
}

prop_t *prop_group_create_prop(prop_group_t *self, prop_config_t *config) {
    void *result = mem->realloc(self->props, sizeof(prop_t*) * self->prop_count + 1);

    if (result != NULL) {
        self->props = result;

        if (config == NULL) {
            prop_config_t tmp = PROP_CONFIG_DEFAULT();
            config = &tmp;
        }

        if (config->impl == NULL) {
            config->impl = self->impl;
        }

        prop_t *prop = prop_create(config);

        if (prop == NULL) {
            error(CODE_ALLOC_FAIL, "failed to create prop_t");
            return NULL;
        }
        
        try(prop_group_add_prop(self, prop));
        
        return prop;
    } else {
        error(CODE_ALLOC_FAIL, "failed to alloc for prop_t");
        return NULL;
    }
}


prop_t *prop_group_find(prop_group_t *self, prop_id_t id, char *name) {
    for (int i = 0; i < self->prop_count; i++) {
        if (self->props[i]->id == id || strcmp(self->props[i]->name, name) == 0) {
            return self->props[i];
        }
    }

    return NULL;
}

prop_t *__prop_find_in_group(prop_group_t *self, prop_id_t id, char *name) {
    for (int i = 0; i < self->prop_count; i++) {
        if (self->props[i]->id == id || strcmp(self->props[i]->name, name) == 0) {
            return self->props[i];
        }
    }

    return NULL;
}

prop_t *prop_find(prop_id_t prop_id) {
    if (!hashtable_is_initialized(&__props)) {
        return NULL;
    } else {
        return hashtable_get(&__props, &prop_id);
    }
}

prop_t *prop_search(prop_id_t prop_id, char *prop_name, prop_id_t group_id, search_combine_t search_combine) {
    if (!hashtable_is_initialized(&__props)) {
        return NULL;
    }
    
    prop_t *result = NULL;

    if (result == NULL && prop_id > 0) {
        result = hashtable_get(&__props, &prop_id);

        if (search_combine == SEARCH_COMBINE_AND && result == NULL) {
            return NULL;
        }
    }

    if (prop_name != NULL) {
        if (search_combine == SEARCH_COMBINE_AND || 
            (search_combine == SEARCH_COMBINE_OR && result == NULL)) {
            // find by name (case sensitive)
            len_t count = hashtable_get_count(&__props);
            void **values = hashtable_get_values(&__props);

            for (int i = 0; i < count; i++) {
                prop_t *prop = values[i];
                if (strcmp(prop->name, prop_name) == 0) {
                    result = prop;
                    break;
                }
            }

            mem->free(values);

            if (search_combine == SEARCH_COMBINE_AND && result == NULL) {
                return NULL;
            }
        }
    }

    if (group_id > 0) {
        if (search_combine == SEARCH_COMBINE_AND || 
            (search_combine == SEARCH_COMBINE_OR && result == NULL)) {
            if (result == NULL) {
                // find in group
                prop_group_t *grp = hashtable_get(&__groups, &group_id);
                if (grp != NULL) {
                    result = __prop_find_in_group(grp, prop_id, prop_name);
                }
            } else if (search_combine == SEARCH_COMBINE_AND) {
                // check if found prop is in group
                if (result->group_id != group_id) {
                    result = NULL;
                }
            }
        }
    }
    
    return result;
}

prop_group_t **prop_group_all(len_t *count) {
    if (!hashtable_is_initialized(&__groups)) {
        *count = 0;
        return NULL;
    } else {
        *count = hashtable_get_count(&__props);
        void **values = hashtable_get_values(&__groups);
        return (prop_group_t**)values;
    }
}

void prop_group_dispose(prop_group_t *self) {
    if (self == NULL) return;

    mem->try_free(self->name);

    if (self->props != NULL) {
        for (int i = 0; i < self->prop_count; i++) {
            prop_t *prop = self->props[i];
            if (prop != NULL) {
                prop_dispose(prop);
            }
        }
        mem->free(self->props);
    }

    self->prop_count = 0;
    self->props = NULL;
    self->impl = NULL;
    self->name = NULL;
    self->id = 0;

    hashtable_remove(&__groups, &self->id, NULL);
}





/********* PROPS *********/
prop_t *prop_create(prop_config_t *config) {
    prop_t *self = mem->alloc(sizeof(prop_t));
    prop_init(self, config);
    return self;
}

void prop_init(prop_t *prop, prop_config_t *config) {
    if (config == NULL) {
        prop_config_t tmp = PROP_CONFIG_DEFAULT();
        config = &tmp;
    }
    
    __prop_reset(prop);
#if OS_CAPS(CORE_EVENTS)
    event_init(&prop->value_changed);
#endif

    if (config->name != NULL) {
        prop->name = mem->strdup(config->name);
    } else {
        prop->name = NULL;
    }
    if (config->description != NULL) {
        prop->description = mem->strdup(config->description);
    } else {
        prop->description = NULL;
    }
    prop->datatype = config->datatype;
    prop->id = __get_id();
    prop->impl = config->impl;
    prop->pvalue = config->pvalue;
    prop->get_value = config->getter != NULL ? config->getter : (config->pvalue != NULL ? prop_getter_default : NULL);
    prop->set_value = config->setter != NULL ? config->setter : (config->pvalue != NULL ? prop_setter_default : NULL);

    if (config->actions > PROP_ACTION_NONE) {
        prop->actions = config->actions;
    } else {
        if (prop->get_value != NULL) {
            prop->actions |= PROP_ACTION_READ;
        }
        if (prop->set_value != NULL) {
            prop->actions |= PROP_ACTION_WRITE;
        }
        if (prop->set_value != NULL || prop->get_value != NULL) {
            prop->actions |= PROP_ACTION_BIND;
        }
    }
    __verify_hashtable(&__props, sizeof(prop_t));

    hashtable_insert(&__props, &prop->id, prop);
}


void *prop_get_value(prop_t *self) {
    if (self->get_value != NULL && self->actions & PROP_ACTION_READ) {
        return self->get_value(self);
    } else {
        error(CODE_INVALID_ACTION, "prop does not have a get_value function");
        return NULL;
    }
}

float prop_get_float(prop_t *self) {
    if (self->datatype != DATATYPE_FLOAT32) {
        warn("prop_get_float: prop %s is not of type float32, it is %d", self->name, self->datatype);
    }
    void *value = prop_get_value(self);
    if (value != NULL) {
        return *(float*)value;
    } else {
        error(CODE_INVALID_OPERATION, "prop_get_float: value is NULL");
        return NAN;
    }
}

bool prop_get_bool(prop_t *self) {
    if (self->datatype != DATATYPE_BOOL) {
        warn("prop_get_bool: prop %s is not of type bool, it is %d", self->name, self->datatype);
    }
    void *value = prop_get_value(self);
    if (value != NULL) {
        return *(bool*)value;
    } else {
        error(CODE_INVALID_OPERATION, "prop_get_bool: value is NULL");
        return false;
    }
}

uint32_t prop_get_uint32(prop_t *self) {
    if (self->datatype != DATATYPE_UINT32) {
        warn("prop_get_uint32: prop %s is not of type uint32, it is %d", self->name, self->datatype);
    }
    void *value = prop_get_value(self);
    if (value != NULL) {
        return *(uint32_t*)value;
    } else {
        error(CODE_INVALID_OPERATION, "prop_get_uint32: value is NULL");
        return false;
    }
}

int32_t prop_get_int32(prop_t *self) {
    if (self->datatype != DATATYPE_INT32) {
        warn("prop_get_int32: prop %s is not of type int32, it is %d", self->name, self->datatype);
    }
    void *value = prop_get_value(self);
    if (value != NULL) {
        return *(int32_t*)value;
    } else {
        error(CODE_INVALID_OPERATION, "prop_get_int32: value is NULL");
        return false;
    }
}

char *prop_get_str(prop_t *self) {
    if (self->datatype != DATATYPE_STRING) {
        warn("prop_get_str: prop %s is not of type string, it is %d. call prop_to_str instead", self->name, self->datatype);
        return prop_to_str(self);
    }
    void *value = prop_get_value(self);
    return (char*)value;
}

char *prop_to_str(prop_t *self) {
    if (self->datatype == DATATYPE_STRING) {
        return prop_get_str(self);
    } else {
        return datatype_to_string(self->datatype, prop_get_value(self), PROP_STR_MAX_LEN);
    }
}

code_t prop_set_value(prop_t *self, void *value, len_t len) {
    if (!has_flags(self->actions, PROP_ACTION_WRITE)) {
        return error(CODE_ACCESS_DENIED, "prop %s is not writable", self->name);
    }

    void *prev_value = NULL;
    prop_changed_event_args_t args = {
        .prev_value = NULL,
        .new_value = value
    };

    if (has_flags(self->actions, PROP_ACTION_READ)) {
        void *prev_value = self->get_value(self);
        if (datatype_is_scalar(self->datatype)) {
            // for scalar values (int, float, etc.) we need to copy the value to a new memory location
            // because the reference will be to the same memory location as the original value
            // so it will change when we update it
            len_t data_size = datatype_get_size(self->datatype, 0, self->pvalue);
            byte_t prev_value_data[data_size];
            memcpy(prev_value_data, prev_value, data_size);
            args.prev_value = prev_value_data;
        }
    }

    if (self->set_value != NULL) {
        code_t result = self->set_value(self, value, len);
        
        if (FAILURE) {
            return error(result, "prop_set_value: failed to set value for prop %s", self->name);
        }
    } else {
#if OS_CAPS(CORE_EVENTS)
        if (self->value_changed.subscriber_count == 0) {
            return error(CODE_INVALID_ACTION, "prop_set_value: prop %s does not have a set_value function and has no subscribers for value_changed event", self->name);
        }
#endif
    }

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->value_changed, self, &args);
#endif

    return CODE_SUCCESS;
}

code_t prop_set_float(prop_t *self, float value) {
    if (self->datatype != DATATYPE_FLOAT32) {
        warn("prop_set_float: prop %s is not of type float32, it is %d", self->name, self->datatype);
    }
    return prop_set_value(self, &value, sizeof(float));
}

code_t prop_set_bool(prop_t *self, bool value) {
    if (self->datatype != DATATYPE_BOOL) {
        warn("prop_set_bool: prop %s is not of type bool, it is %d", self->name, self->datatype);
    }
    return prop_set_value(self, &value, sizeof(bool));
}

code_t prop_set_uint32(prop_t *self, uint32_t value) {
    if (self->datatype != DATATYPE_UINT32) {
        warn("prop_set_uint32: prop %s is not of type uint32, it is %d", self->name, self->datatype);
    }
    return prop_set_value(self, &value, sizeof(uint32_t));
}

code_t prop_set_uint8(prop_t *self, uint8_t value) {
    if (self->datatype != DATATYPE_UINT8) {
        warn("prop_set_uint8: prop %s is not of type uint8, it is %d", self->name, self->datatype);
    }
    return prop_set_value(self, &value, sizeof(uint8_t));
}

code_t prop_set_int32(prop_t *self, int32_t value) {
    if (self->datatype != DATATYPE_INT32) {
        warn("prop_set_int32: prop %s is not of type int32, it is %d", self->name, self->datatype);
    }
    return prop_set_value(self, &value, sizeof(int32_t));
}

code_t prop_set_int8(prop_t *self, int8_t value) {
    if (self->datatype != DATATYPE_INT8) {
        warn("prop_set_int8: prop %s is not of type int8, it is %d", self->name, self->datatype);
    }
    return prop_set_value(self, &value, sizeof(int8_t));
}

code_t prop_set_str(prop_t *self, char *value) {
    if (self->datatype != DATATYPE_STRING) {
        warn("prop_set_str: prop %s is not of type string, it is %d", self->name, self->datatype);
    }
    return prop_set_value(self, value, strnlen(value, PROP_STR_MAX_LEN));
}

prop_t *prop_find_in_group(prop_group_t *group, prop_id_t prop_id, char *prop_name) {
    for (int i = 0; i < group->prop_count; i++) {
        if (group->props[i]->id == prop_id || strcmp(group->props[i]->name, prop_name) == 0) {
            return group->props[i];
        }
    }

    return NULL;
}

prop_t **prop_all(len_t *count) {
    if (!hashtable_is_initialized(&__props)) {
        *count = 0;
        return NULL;
    } else {
        *count = hashtable_get_count(&__props);
        void **values = hashtable_get_values(&__props);
        return (prop_t**)values;
    }
}

void prop_dispose(prop_t *self) {
    if (self == NULL) return;

    hashtable_remove(&__props, &self->id, NULL);
    
    if (self->name != NULL) {
        mem->try_free(self->name);
    }
    if (self->description != NULL) {
        mem->try_free(self->description);
    }
    if (self->impl != NULL) {
        self->impl = NULL;
    }

    event_dispose(&self->value_changed);
}



//======== EXT_PROPS ========//
ext_prop_group_t *prop_group_register_ext(prop_group_t *group) {
    __verify_ext_hashtable(&__ext_groups, sizeof(ext_prop_group_t));

    prop_group_t *new_group = mem->alloc(sizeof(prop_group_t));
    new_group->id = group->id;
    new_group->name = group->name;
    new_group->prop_count = group->prop_count;
    new_group->props = NULL;
    new_group->impl = NULL;

    ext_prop_group_t *ext_group = mem->alloc(sizeof(ext_prop_group_t));
    ext_group->group = new_group;
    ext_group->ext_props = NULL;

    hashtable_insert(__ext_groups, &new_group->id, ext_group);

    if (group->prop_count > 0 && group->props != NULL) {
        new_group->props = mem->alloc(sizeof(prop_t*) * group->prop_count);
        ext_group->ext_props = mem->alloc(sizeof(ext_prop_t*) * group->prop_count); 
        
        for (int i = 0; i < group->prop_count; i++) {
            ext_prop_t *ext_prop = prop_register_ext(group->props[i]);
            new_group->props[i] = ext_prop->prop;
            ext_group->ext_props[i] = ext_prop;
        }
    } else {
        ext_group->ext_props = NULL;
    }

    return ext_group;
}

static void *__ext_prop_get_value(prop_t *self) {
    ext_prop_t *ext_prop = hashtable_get(__ext_props, &self->id);
    if (ext_prop != NULL) {
        return ext_prop->pvalue;
    } else {
        error(CODE_INVALID_ACTION, "ext_prop does not have a get_value function");
        return NULL;
    }
}

static code_t __ext_prop_set_value(prop_t *self, void *value, len_t len) {
    ext_prop_t *ext_prop = hashtable_get(__ext_props, &self->id);

    if (ext_prop == NULL) {
        return error(CODE_KEY_NOT_FOUND, "ext_prop not found for prop %d", self->id);
    }

    ext_prop->pvalue = value;
    ext_prop->len = len;
    // TODO: sync with server? set is_dirty flag?

    return CODE_SUCCESS;
}

ext_prop_t *prop_register_ext(prop_t *prop) {
    __verify_ext_hashtable(&__ext_props, sizeof(ext_prop_t));

    prop_t *new_prop = mem->alloc(sizeof(prop_t));
    new_prop->id = prop->id;
    new_prop->group_id = prop->group_id;
    new_prop->datatype = prop->datatype;
    new_prop->actions = prop->actions;
    new_prop->name = prop->name;
    new_prop->description = prop->description;
    new_prop->impl = NULL;
    new_prop->is_ext = true;
    new_prop->get_value = &__ext_prop_get_value;
    new_prop->set_value = &__ext_prop_set_value;

    // memcpy(new_prop, prop, sizeof(prop_t));
    // new_prop->id = EXT_PROP_START_ID + prop->id;

    ext_prop_t *ext_prop = mem->alloc(sizeof(ext_prop_t));
    ext_prop->prop = new_prop;
    ext_prop->pvalue = NULL;
    ext_prop->len = 0;

    hashtable_insert(__ext_props, &new_prop->id, ext_prop);

    return ext_prop;
}

ext_prop_t *prop_find_ext(prop_id_t prop_id) {
    if (!hashtable_is_initialized(__ext_props)) {
        return NULL;
    } else {
        return hashtable_get(__ext_props, &prop_id);
    }
}

ext_prop_t **prop_ext_all(len_t *count) {
    if (!hashtable_is_initialized(__ext_props)) {
        *count = 0;
        return NULL;
    } else {
        *count = hashtable_get_count(&__props);
        void **values = hashtable_get_values(__ext_props);
        return (ext_prop_t**)values;
    }
}

len_t prop_ext_count() {
    return hashtable_get_count(__ext_props);
}

#endif