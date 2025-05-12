#pragma once

#include "t3/core.h"
#include "t3/core/bin.h"
#include "t3/serialization.h"
#include "t3/runtime.h"


#if OS_CAPS(CORE_PROPS)


#define PROP_GROUP_DEF_ID 1
#define PROP_STR_MAX_LEN 1024

struct __prop;

typedef id32_t prop_id_t;
typedef void*(*prop_getter_t)(struct __prop *self);
typedef code_t(*prop_setter_t)(struct __prop *self, void *value, len_t len);

typedef enum {
    PROP_ACTION_NONE = 0,
    PROP_ACTION_READ = 1,
    PROP_ACTION_WRITE = 2,
    PROP_ACTION_BIND = 4,
    PROP_ACTION_RESET = 8,
    PROP_ACTION_SAVE = 16,
} prop_action_t;

typedef struct {
    void *prev_value;
    void *new_value;
} prop_changed_event_args_t;

typedef struct __prop {
    prop_id_t id;
    prop_id_t group_id;
    char *name;
    datatype_t datatype;
    char *description;
    void *impl;
    void *pvalue;
    bool is_ext;
    prop_action_t actions;
    // used internally inside prop_get_value, should not be called by user code...
    void *(*get_value)(struct __prop *self);
    // used internally inside prop_set_value, should not be called by user code...
    code_t (*set_value)(struct __prop *self, void *value, len_t len);
#if OS_CAPS(CORE_EVENTS)
    event_t value_changed;
#endif
} prop_t;

typedef struct {
    char *name;
    char *description;
    datatype_t datatype;
    prop_action_t actions;
    void *impl;
    void *pvalue;
    prop_getter_t getter;
    prop_setter_t setter;
    bool is_ext;
} prop_config_t;

#define __PROP_CONFIG_DEFAULT_VALUES \
    .name = NULL, \
    .description = NULL, \
    .datatype = DATATYPE_UNKNOWN, \
    .actions = PROP_ACTION_NONE, \
    .impl = NULL, \
    .pvalue = NULL, \
    .getter = prop_getter_default, \
    .setter = prop_setter_default, \
    .is_ext = false, \

#define PROP_CONFIG_DEFAULT() ((prop_config_t){ \
    __PROP_CONFIG_DEFAULT_VALUES \
})

#define PROP_CONFIG(...) ((prop_config_t){ \
    __PROP_CONFIG_DEFAULT_VALUES \
    __VA_ARGS__ \
})

typedef struct {
    prop_id_t id;
    char *name;
    void *impl;
    len_t prop_count;
    prop_t **props;
} prop_group_t;

typedef struct {
    prop_t *prop;
    void *pvalue;
    len_t len;
} ext_prop_t;

typedef struct {
    prop_group_t *group;
    ext_prop_t **ext_props;
} ext_prop_group_t;


#if OS_CAPS(CORE_RUNTIME)
extern runtime_info_t prop_group_runtime;
extern runtime_info_t prop_runtime;
#endif

extern prop_group_t def_prop_grp;
extern prop_getter_t prop_getter_default;
extern prop_setter_t prop_setter_default;


prop_group_t *prop_group_create(char *name, void *impl);
void prop_group_init(prop_group_t *self, char *name, void *impl);
code_t prop_group_add_prop(prop_group_t *self, prop_t *prop);
prop_t *prop_group_create_prop(prop_group_t *self, prop_config_t *config);
prop_t *prop_group_find(prop_group_t *self, prop_id_t id, char *name);
prop_group_t **prop_group_all(len_t *count);
void prop_group_dispose(prop_group_t *self);

prop_t *prop_create(prop_config_t *config);
void prop_init(prop_t *prop, prop_config_t *config);
prop_t *prop_find(prop_id_t prop_id);
prop_t *prop_search(prop_id_t prop_id, char *prop_name, prop_id_t group_id, search_combine_t search_combine);
prop_t **prop_all(len_t *count);
code_t prop_set_value(prop_t *self, void *value, len_t len);
code_t prop_set_float(prop_t *self, float value);
code_t prop_set_bool(prop_t *self, bool value);
code_t prop_set_uint8(prop_t *self, uint8_t value);
code_t prop_set_uint32(prop_t *self, uint32_t value);
code_t prop_set_int8(prop_t *self, int8_t value);
code_t prop_set_int32(prop_t *self, int32_t value);
code_t prop_set_str(prop_t *self, char *value);
void *prop_get_value(prop_t *self);
float prop_get_float(prop_t *self);
bool prop_get_bool(prop_t *self);
uint32_t prop_get_uint32(prop_t *self);
int32_t prop_get_int32(prop_t *self);
char *prop_get_str(prop_t *self);
char *prop_to_str(prop_t *self);
void prop_dispose(prop_t *self);

ext_prop_group_t *prop_group_register_ext(prop_group_t *group);
prop_t *prop_find_in_group(prop_group_t *group, prop_id_t prop_id, char *prop_name);
ext_prop_t *prop_register_ext(prop_t *prop);
ext_prop_t *prop_find_ext(prop_id_t prop_id);
ext_prop_t **prop_ext_all(len_t *count);
len_t prop_ext_count();

#endif