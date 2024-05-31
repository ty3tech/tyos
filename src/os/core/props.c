#include "t3/props.h"
#include "t3/log.h"
#include "t3/shared/hash.h"

prop_group_t def_prop_grp = {
    .id = PROP_GROUP_DEF_ID,
    .name = "default",
    .prop_count = 0,
    .props = NULL
};

static void *__def_prop_getter(prop_t *self) {
    return self->impl;
}

static void __def_prop_setter(prop_t *self, void *value) {
    self->impl = value;
}

prop_getter_t def_prop_getter = &__def_prop_getter;
prop_setter_t def_prop_setter = &__def_prop_setter;

// TODO: create a struct "id_gen" to handle id creation, thread safety, etc. to use here and in controls, etc.
static idgen_t __idgen = {0};
// TODO: does it make sense to have a hashtable of prop groups? or just use an array?
hashtable_t __groups = {0};
hashtable_t __props = {0};

static prop_id_t __get_id() {
    if (__idgen.__next_id < 2) {
        // 1 is reserved for default group
        idgen_init(&__idgen, 2);
    }
    return idgen_next(&__idgen);
}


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

static serialized_fields_t *__prop_get_fields(void *impl) {
    prop_t *self = (prop_t *)impl;
    __prop_fields.fields[0].pvalue = &self->id;
    __prop_fields.fields[1].pvalue = &self->group_id;
    __prop_fields.fields[2].pvalue = &self->name;
    __prop_fields.fields[3].pvalue = &self->description;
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

static void __prop_dispose(void *impl) {
    prop_t *self = (prop_t *)impl;
    tfree(self->name, strsize(self->name));
    tfree(self->description, strsize(self->description));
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
}

runtime_info_t prop_runtime = {
    .size = sizeof(prop_t),
    .reset = &__prop_reset,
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
    __prop_group_fields.fields[1].pvalue = &self->name;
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

static void __prop_group_dispose(void *impl) {
    prop_group_t *self = (prop_group_t *)impl;
    // TODO: free props array?
    tfree(self->props, sizeof(prop_t *) * self->prop_count);
    tfree(self->name, strsize(self->name));
}

static void __prop_group_reset(void *impl) {
    prop_group_t *self = (prop_group_t *)impl;
    self->id = 0;
    self->name = NULL;
    self->prop_count = 0;
    self->props = NULL;
    self->impl = NULL;
}

runtime_info_t prop_group_runtime = {
    .size = sizeof(prop_group_t),
    .reset = &__prop_group_reset,
    .serializable = {
        .get_fields = &__prop_group_get_fields,
        .on_deserialized = NULL,
    },
    .disposable = {
        .dispose = &__prop_group_dispose,
    }
};

void prop_group_init(prop_group_t *self, char *name, void *impl) {
    __prop_group_reset(self);
    self->name = name;
    self->id = __get_id();
    self->impl = impl;

    if (!hashtable_is_initialized(&__groups)) {
        hashtable_init(&__groups, sizeof(prop_group_t) * 5, sizeof(prop_id_t), NULL, key_compare_by_val, 0);
    }

    hashtable_insert(&__groups, &self->id, self);
}

prop_t *prop_group_add(prop_group_t *self, char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value)) {
    void *result = trealloc(self->props, sizeof(prop_t*) * self->prop_count + 1);

    if (result != NULL) {
        self->props = result;

        prop_t *prop = prop_create(prop_name, datatype, impl == NULL ? self->impl : impl, get, set);
        self->props[self->prop_count] = prop;
        self->prop_count++;
        prop->group_id = self->id;
        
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
            void **values = hashtable_values(&__props);
            len_t count = hashtable_len(&__props);

            for (int i = 0; i < count; i++) {
                prop_t *prop = values[i];
                if (strcmp(prop->name, prop_name) == 0) {
                    result = prop;
                    break;
                }
            }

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
        void **values = hashtable_values(&__groups);
        *count = hashtable_len(&__groups);
        return (prop_group_t**)values;
    }
}

prop_t *prop_create(char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value)) {
    prop_t *self = talloc(sizeof(prop_t));
    prop_init(self, prop_name, datatype, impl, get, set);
    return self;
}

void prop_init(prop_t *prop, char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value)) {
    __prop_reset(prop);
    prop->name = prop_name;
    prop->datatype = datatype;
    prop->id = __get_id();
    prop->impl = impl;
    prop->get_value = get;
    prop->set_value = set;

    if (prop->get_value != NULL) {
        prop->actions |= PROP_ACTION_READ;
    }
    if (prop->set_value != NULL) {
        prop->actions |= PROP_ACTION_WRITE;
    }
    if (prop->set_value != NULL || prop->get_value != NULL) {
        prop->actions |= PROP_ACTION_BIND;
    }

    if (!hashtable_is_initialized(&__props)) {
        hashtable_init(&__props, sizeof(prop_t) * 5, sizeof(prop_id_t), NULL, key_compare_by_val, 0);
    }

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

void prop_set_value(prop_t *self, void *value) {
    if (self->set_value != NULL && self->actions & PROP_ACTION_WRITE) {
        self->set_value(self, value);
    } else {
        error(CODE_INVALID_ACTION, "prop does not have a set_value function");
    }
}

prop_t **prop_all(len_t *count) {
    if (!hashtable_is_initialized(&__props)) {
        *count = 0;
        return NULL;
    } else {
        void **values = hashtable_values(&__props);
        *count = hashtable_len(&__props);
        return (prop_t**)values;
    }
}