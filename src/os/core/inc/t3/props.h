#pragma once

#include "t3/core.h"
#include "t3/bin.h"
#include "t3/serialization.h"
#include "t3/runtime.h"


#define PROP_GROUP_DEF_ID 1

struct __prop;

typedef id32_t prop_id_t;
typedef void*(*prop_getter_t)(struct __prop *self);
typedef void(*prop_setter_t)(struct __prop *self, void *value);



typedef enum {
    PROP_ACTION_NONE = 0,
    PROP_ACTION_READ = 1,
    PROP_ACTION_WRITE = 2,
    PROP_ACTION_BIND = 4,
    PROP_ACTION_RESET = 8,
    PROP_ACTION_SAVE = 16,
} prop_action_t;

typedef struct __prop {
    prop_id_t id;
    prop_id_t group_id;
    char *name;
    datatype_t datatype;
    char *description;
    void *impl;
    prop_action_t actions;
    void *(*get_value)(struct __prop *self);
    void (*set_value)(struct __prop *self, void *value);
} prop_t;

typedef struct {
    prop_id_t id;
    char *name;
    void *impl;
    len_t prop_count;
    prop_t **props;
} prop_group_t;

extern runtime_info_t prop_group_runtime;
extern runtime_info_t prop_runtime;

extern prop_group_t def_prop_grp;
extern prop_getter_t def_prop_getter;
extern prop_setter_t def_prop_setter;


void prop_group_init(prop_group_t *self, char *name, void *impl);
prop_t *prop_group_add(prop_group_t *self, char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value));
prop_t *prop_group_find(prop_group_t *self, prop_id_t id, char *name);
prop_group_t **prop_group_all(len_t *count);

prop_t *prop_create(char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value));
void prop_init(prop_t *prop, char *prop_name, datatype_t datatype, void *impl,
    void *(*get)(prop_t *self), void (*set)(prop_t *self, void *value));
prop_t *prop_find(prop_id_t id);
prop_t *prop_search(prop_id_t prop_id, char *prop_name, prop_id_t group_id, search_combine_t search_combine);
void *prop_get_value(prop_t *self);
void prop_set_value(prop_t *self, void *value);
prop_t **prop_all(len_t *count);
