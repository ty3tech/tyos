#pragma once


#include "t3/core.h"
#include "t3/core/containers/hashtable.h"


#define cr_begin() switch (cr->state) { case 0:
#define cr_yield() do { cr->state = __LINE__; return; case __LINE__:; } while (0)
#define cr_yieldx(_x) do { cr->state = __LINE__; return _x; case __LINE__:; } while (0)
#define cr_context(_type, _name) _type *_name; if (hashtable_contains_key(&cr->context, #_name)) { _name = hashtable_get(&cr->context, #_name); } else { _name = mem->alloc0(sizeof(_type)); hashtable_insert(&cr->context, #_name, _name); }
#define cr_end(_code) } cr_dispose(cr); cr->result = _code;
#define cr_endx(_code, _x) } cr_dispose(cr); cr->result = _code;return _x


typedef struct {
    int state;
    code_t result;
    hashtable_t context;
} cr_t;


cr_t *cr_create();
void cr_init(cr_t *cr);
bool cr_is_finished(cr_t *cr);
void cr_dispose(cr_t *cr);
