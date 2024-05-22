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
static prop_id_t __next_id = 1;
// TODO: does it make sense to have a hashtable of prop groups? or just use an array?
hashtable_t __groups;
hashtable_t __props;

static prop_id_t __get_id() {
    // TODO: async lock
    return __next_id++;
}

void prop_group_init(prop_group_t *self, char *name, void *impl) {
    self->name = name;
    self->id = __get_id();
    self->impl = impl;
    self->prop_count = 0;
    self->props = NULL;

    if (!hashtable_is_initialized(&__groups)) {
        hashtable_init(&__groups, sizeof(prop_group_t) * 5, sizeof(prop_id_t), NULL, NULL, 0);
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

prop_t *prop_find(prop_id_t id, char *name, prop_id_t group) {
    prop_t *result = NULL;

    if (group > 0) {
        prop_group_t *grp = hashtable_get(&__groups, &group);
        if (grp != NULL) {
            result = prop_group_find(grp, id, name);
        }
    } else {
        void **values = hashtable_values(&__groups);
        len_t count = hashtable_len(&__groups);

        for (int i = 0; i < count; i++) {
            prop_group_t *grp = values[i];
            result = prop_group_find(grp, id, name);
            if (result != NULL) {
                break;
            }
        }
    }
    
    return result;
}

prop_group_t **prop_group_all(len_t *count) {
    void **values = hashtable_values(&__groups);
    *count = hashtable_len(&__groups);
    return (prop_group_t**)values;
}

prop_t *prop_create(char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value)) {
    prop_t *self = talloc(sizeof(prop_t));
    prop_init(self, prop_name, datatype, impl, get, set);
    return self;
}

void prop_init(prop_t *prop, char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value)) {
    prop->name = prop_name;
    prop->datatype = datatype;
    prop->id = __get_id();
    prop->impl = impl;
    prop->get_value = get;
    prop->set_value = set;
    prop->actions = PROP_ACTION_NONE;
    prop->group_id = PROP_GROUP_DEF_ID;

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
    void **values = hashtable_values(&__props);
    *count = hashtable_len(&__props);
    return (prop_t**)values;
}