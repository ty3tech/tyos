#pragma once

#include "t3_common.h"
#include "t3/hal/core.h"


typedef enum {
    SEARCH_COMBINE_DEFAULT = 0,
    SEARCH_COMBINE_AND = 1,
    SEARCH_COMBINE_OR = 2,
} search_combine_t;

// TODO: implement in containers
typedef struct __enumerator {
    void *current;
    bool (*move_next)(struct __enumerator *self);
    void *impl;
} enumerator_t;

typedef enum {
    PRIMITIVE_CHANGE_OP_NONE = 0,
    PRIMITIVE_CHANGE_OP_ADD,
    PRIMITIVE_CHANGE_OP_SUB,
    PRIMITIVE_CHANGE_OP_MUL,
    PRIMITIVE_CHANGE_OP_DIV,
    PRIMITIVE_CHANGE_OP_SET,
} primitive_change_op_t;



#define DEF_SEARCH_COMBINE SEARCH_COMBINE_AND



__decl_initializer__(atomic_ops);



void idgen_init(idgen_t *self, id32_t start_id);
id32_t idgen_next(idgen_t *self);
id32_t idgen_peek(idgen_t *self);
uint64_t idgen_checksum(idgen_t *self);

bool opt_is_required(opt_t *opt);
bool opt_is_null(opt_t *opt);
bool opt_has_value(opt_t *opt);
bool opt_is_true(opt_t *opt);
bool opt_is_false(opt_t *opt);
bool opt_is_required(opt_t *opt);
bool opt_get_default(opt_t *opt);
bool opt_get_value(opt_t *opt);
bool opt_set_value(opt_t *opt, bool value);
bool opt_set_null(opt_t *opt, bool is_null);
bool opt_set_default(opt_t *opt, bool def_value);
bool opt_set_required(opt_t *opt, bool required);

len_t primitive_value_print(primitive_value_t *value, datatype_t datatype, char *buf, size_t buf_len);

// TODO: settle on a simple consistent naming scheme for these macros
// that isn't likely to collide or conflict with other libraries or user code.
// maybe something like _OR_() or AORB() (a or b) or VALUE

// returns the first value if it's not null, otherwise returns the second value as a default.
#define _OR_(_value, _default) (_value != NULL ? _value : _default)
// returns the first value if it's not null, otherwise returns the second value as a default.
#define VAL_OR_DEF(_value, _default) (_value != NULL ? _value : _default)
// returns A if it's not null, otherwise returns B.
#define AORB(_a, _b) (_a != NULL ? _a : _b)
