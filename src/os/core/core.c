#include "t3_common.h"
#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/core/log.h"
#include "t3/containers/hashtable.h"
#include "t3/hal/sys.h"
#include <stdarg.h>
#include <string.h>



const va_list valist_empty = {0};
code_t _os_code;
int _native_code;
const char STR_TERM = '\0';

WEAK void hal_nop(void) {
    asm volatile("nop");
}

void nop(void) {
    hal_nop();
}


int prioritizable_compare(datatype_comparison_t *comparison) {
    prioritizable_i *a = (prioritizable_i *)comparison->a;
    prioritizable_i *b = (prioritizable_i *)comparison->b;

    return GET_PRIORITY(a->priority, b->priority);
}


void idgen_init(idgen_t *self, id32_t start_id) {
    // reserve id 0 for null
    if (start_id == 0) {
        warn("id 0 is reserved, starting from 1");
        start_id = 1;
    }
    self->__next_id = start_id;
}

id32_t idgen_next(idgen_t *self) {
    if (self->__next_id == 0) {
        // warn("idgen not initialized, initializing...");
        idgen_init(self, 1);
    }
    // TODO: thread safety, atomic increment
    return self->__next_id++;
}

id32_t idgen_peek(idgen_t *self) {
    if (self->__next_id == 0) {
        // warn("idgen not initialized, initializing...");
        idgen_init(self, 1);
    }
    // TODO: thread safety, atomic increment
    return self->__next_id;
}

uint64_t idgen_checksum(idgen_t *self) {
    if (self->__next_id == 0) {
        // warn("idgen not initialized, initializing...");
        idgen_init(self, 1);
        return 0;
    }

    uint64_t checksum = 0;
    for (int i = 1; i < self->__next_id; i++) {
        checksum += i;
    }
    
    // TODO: thread safety, atomic increment
    return checksum;
}

const char *code_to_string(code_t os_code) {
    // TODO: maybe generate this?
    return "?";
}

WEAK const char_t *hal_code_to_string(int native_code) {
    return "?";
}

code_t _try_os(code_t os_code, void *stack_ptr, const char_t *file, int line, 
    const char_t *function, const char_t *expression) {
    return handle_error_code(os_code, hal_sys_translate_os_code(os_code), false, NULL, 
        stack_ptr, file, line, function, expression);
}

code_t _try_hal(int hal_code, void *stack_ptr, const char_t *file, int line, 
    const char_t *function, const char_t *expression) {
    return handle_error_code(hal_sys_translate_native_code(hal_code), hal_code, false, NULL, 
        stack_ptr, file, line, function, expression);
}

WEAK code_t handle_error_code(code_t result, int native_err, bool panic_on_err, catch_t catch, 
    void *stack_ptr, const char_t *file, int line, 
    const char_t *function, const char_t *expression) {
    if (FAILURE) {
        if (catch != NULL) {
            ex_t ex = {
                .os_code = result,
                .os_code_str = code_to_string(result),
                .native_code = native_err,
                .native_code_str = hal_code_to_string(native_err),
                .stack_ptr = stack_ptr,
                .file = file,
                .line = line,
                .function = function,
                .expression = expression
            };
            code_t retry = catch(&ex);

            if (retry >= SUCCESS) {
                return retry;
            }
        }
        heading1("BEGIN handle_error_code");
        if (panic_on_err) {
            hal_sys_panic(result, "handle_error_code failed at 0x%p\nos_code=%d (%s), native_code=%d (%s)\nfile: \"%s %d:1\"\nfunc: %s\nexpression: %s\n", 
                stack_ptr,
                result, code_to_string(result), native_err, hal_code_to_string(native_err),
                file, line, function, expression);
        } else {
            error(result, "handle_error_code failed at 0x%p\nos_code=%d (%s), native_code=%d (%s)\nfile: \"%s %d:1\"\nfunc: %s\nexpression: %s\n", 
                stack_ptr,
                result, code_to_string(result), native_err, hal_code_to_string(native_err),
                file, line, function, expression);
        }
        heading2("END handle_error_code");
    }

    return result;
}



// WEAK void panic(code_t code, const char_t *msg, ...) {
//     va_list valist;
//     va_start(valist, msg);
//     panicv(code, msg, valist);
//     va_end(valist);
// }

// WEAK void panicv(code_t code, const char_t *msg, va_list valist) {
//     error(CODE_PANIC, "!!!!!!!!!! [PANIC] !!!!!!!!!!");
//     error(CODE_PANIC, (char *)msg, valist);
//     error(CODE_PANIC, "!!!!!!!!!! [PANIC] !!!!!!!!!!");

//     hal_sys_panicv(code, msg, valist);
// }


WEAK void hal_sys_panicv(code_t code, const char_t *msg, va_list valist) {
    uint32_t ticks = 0;
    
    while (1) {
        if (ticks == 0) {
            printf("!!!!!!!!!! [PANIC] !!!!!!!!!!");
            vprintf(msg, valist);
            printf("!!!!!!!!!! [PANIC] !!!!!!!!!!");
        }
        ticks++;
        if (ticks > 1000000) {
            ticks = 0;
        }
        hal_nop();
    }
}

WEAK void hal_sys_panic(code_t code, const char_t *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    hal_sys_panicv(code, msg, valist);
    va_end(valist);
}



bool opt_is_null(opt_t *opt) {
    return opt != NULL && has_all_flags(*opt, OPT_MASK_NULL);
}

bool opt_has_value(opt_t *opt) {
    return !opt_is_null(opt);
}

bool opt_is_true(opt_t *opt) {
    return !opt_is_null(opt) && has_all_flags(*opt, OPT_MASK_VALUE);
}

bool opt_is_false(opt_t *opt) {
    return !opt_is_null(opt) && !has_all_flags(*opt, OPT_MASK_VALUE);
}

bool opt_is_required(opt_t *opt) {
    return opt != NULL && has_all_flags(*opt, OPT_MASK_REQ);
}

bool opt_get_default(opt_t *opt) {
    return opt != NULL && has_all_flags(*opt, OPT_MASK_DEF);
}

bool opt_get_value(opt_t *opt) {
    if (opt == NULL) {
        return false;
    }
    if (opt_is_null(opt)) {
        if (opt_is_required(opt)) {
            error(CODE_INVALID_VALUE, "opt_get_value: option is null and required");
        }
        return opt_get_default(opt);
    }
    return has_all_flags(*opt, OPT_MASK_VALUE);
}

bool opt_set_value(opt_t *opt, bool value) {
    if (opt == NULL) {
        return false;
    }
    if (value) {
        *opt |= OPT_MASK_VALUE;
    } else {
        *opt &= ~OPT_MASK_VALUE;
    }
    return value;
}

bool opt_set_null(opt_t *opt, bool is_null) {
    if (opt == NULL) {
        return false;
    }
    if (is_null) {
        *opt |= OPT_MASK_NULL;
    } else {
        *opt &= ~OPT_MASK_NULL;
    }
    return is_null;
}

bool opt_set_default(opt_t *opt, bool def_value) {
    if (opt == NULL) {
        return false;
    }
    if (def_value) {
        *opt |= OPT_MASK_DEF;
    } else {
        *opt &= ~OPT_MASK_DEF;
    }
    return def_value;
}

bool opt_set_required(opt_t *opt, bool required) {
    if (opt == NULL) {
        return false;
    }
    if (required) {
        *opt |= OPT_MASK_REQ;
    } else {
        *opt &= ~OPT_MASK_REQ;
    }
    return required;
}




code_t primitive_value_change(primitive_value_t *self, primitive_value_t *change_amt, datatype_t datatype, primitive_change_op_t op) {
    if (datatype == DATATYPE_FLOAT32) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 + change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 - change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 * change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->f32 == 0.0f) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 / change_amt->f32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.f32 = self->f32 + change_amt->f32}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_FLOAT64) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 + change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 - change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 * change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->f64 == 0.0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 / change_amt->f64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.f64 = self->f64 + change_amt->f64}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT64) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 + change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u64 < change_amt->u64) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 - change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 * change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u64 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 / change_amt->u64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u64 = self->u64 + change_amt->u64}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT32) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 + change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u32 < change_amt->u32) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 - change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 * change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u32 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 / change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u32 = self->u32 + change_amt->u32}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT16) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 + change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u16 < change_amt->u16) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 - change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 * change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u16 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 / change_amt->u16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u16 = self->u16 + change_amt->u16}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_UINT8) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 + change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            if (self->u8 < change_amt->u8) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: subtraction would result in negative value");
            }
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 - change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 * change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->u8 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 / change_amt->u8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.u8 = self->u8 + change_amt->u8}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT64) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 + change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 - change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 * change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i64 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 / change_amt->i64}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i64 = self->i64 + change_amt->i64}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT32) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 + change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 - change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 * change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i32 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 / change_amt->i32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i32 = self->i32 + change_amt->i32}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT16) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 + change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 - change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 * change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i16 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 / change_amt->i16}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i16 = self->i16 + change_amt->i16}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_INT8) {
        if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 + change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 - change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_MUL) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 * change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_DIV) {
            if (change_amt->i8 == 0) {
                return error(CODE_INVALID_VALUE, "primitive_value_change: division by zero");
            }
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 / change_amt->i8}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.i8 = self->i8 + change_amt->i8}, datatype);
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i", op);
        }
    } else if (datatype == DATATYPE_BOOL) {
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, &(primitive_value_t){.bit = change_amt->bit}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD || op == PRIMITIVE_CHANGE_OP_SUB || 
            op == PRIMITIVE_CHANGE_OP_MUL || op == PRIMITIVE_CHANGE_OP_DIV) {
            // any math operation on a boolean is only valid if the change amount is non-zero
            if (change_amt->bit > 0) {
                return primitive_value_set(self, &(primitive_value_t){.bit = !self->bit}, datatype);
            }
        } else if (op == PRIMITIVE_CHANGE_OP_MUL || op == PRIMITIVE_CHANGE_OP_DIV) {
            return error(CODE_INVALID_TYPE, "primitive_value_change: boolean type does not support arithmetic operations");
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for boolean type", op);
        }
    } else if (datatype == DATATYPE_OPT) {
        // opt_t has three states: NULL, TRUE, FALSE, so we will treat add/subtract as 
        // toggling through these states in a circular manner:
        // ADD: NULL -> TRUE -> FALSE -> NULL
        // SUB: NULL -> FALSE -> TRUE -> NULL
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            return primitive_value_set(self, change_amt, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD) {
            // TODO: take into account change_amt? i.e. it could be 0-2 to indicate how many steps to change
            if (has_all_flags(self->opt, OPT_MASK_NULL)) {
                // NULL moves to TRUE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, true);
                set_flags(new_value.opt, OPT_MASK_NULL, false);
                return primitive_value_set(self, &new_value, datatype);
            } else if (has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // TRUE moves to FALSE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                return primitive_value_set(self, &new_value, datatype);
            } else { // if (!has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // FALSE moves to NULL
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                set_flags(new_value.opt, OPT_MASK_NULL, true);
                return primitive_value_set(self, &new_value, datatype);
            }
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            // TODO: take into account change_amt? i.e. it could be 0-2 to indicate how many steps to change
            if (has_all_flags(self->opt, OPT_MASK_NULL)) {
                // NULL moves to FALSE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                set_flags(new_value.opt, OPT_MASK_NULL, false);
                return primitive_value_set(self, &new_value, datatype);
            } else if (!has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // FALSE moves to TRUE
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, true);
                return primitive_value_set(self, &new_value, datatype);
            } else { // if (has_all_flags(self->opt, OPT_MASK_VALUE)) {
                // TRUE moves to NULL
                primitive_value_t new_value = {.opt = self->opt};
                set_flags(new_value.opt, OPT_MASK_VALUE, false);
                set_flags(new_value.opt, OPT_MASK_NULL, true);
                return primitive_value_set(self, &new_value, datatype);
            }
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for option type", op);
        }
    } else if (datatype_is_str(datatype)) {
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            // for strings, we just set the value to the new string
            return primitive_value_set(self, change_amt, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD) {
            // for strings, we concatenate the new string
            // TODO: lots of checking here, we should probably have a str_concat function that handles this
            // probable shouldn't assume the current str value has enough space for the new string
            // so we should probably allocate a new string with enough space for both
            // and if either original string is allocated, we probably need to free it after concatenation
            self->str = strcat(self->str, change_amt->str);
            return CODE_SUCCESS;
        } else if (op == PRIMITIVE_CHANGE_OP_SUB || op == PRIMITIVE_CHANGE_OP_MUL || 
                op == PRIMITIVE_CHANGE_OP_DIV) {
            // TODO: support string subtraction?
            return error(CODE_INVALID_TYPE, "primitive_value_change: string type does not support arithmetic operations");
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for string type", op);
        }
    } else if (datatype_is_ptr(datatype)) {
        if (op == PRIMITIVE_CHANGE_OP_SET) {
            // for pointers, we just set the value to the new pointer
            return primitive_value_set(self, change_amt, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD) {
            return primitive_value_set(self, &(primitive_value_t){.ptr = self->ptr + change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_SUB) {
            return primitive_value_set(self, &(primitive_value_t){.ptr = self->ptr - change_amt->u32}, datatype);
        } else if (op == PRIMITIVE_CHANGE_OP_ADD || op == PRIMITIVE_CHANGE_OP_SUB || 
                op == PRIMITIVE_CHANGE_OP_MUL || op == PRIMITIVE_CHANGE_OP_DIV) {
            return error(CODE_INVALID_TYPE, "primitive_value_change: pointer type does not support arithmetic operations");
        } else {
            return error(CODE_INVALID_TYPE, "primitive_value_change: invalid change operation %i for pointer type", op);
        }
    } else {
        return error(CODE_INVALID_TYPE, "primitive_value_change: datatype %d is not supported for op: %d", datatype, op);
    }

    return CODE_UNHANDLED;
}

code_t primitive_value_set(primitive_value_t *self, primitive_value_t *new_value, datatype_t datatype) {
    if (datatype == DATATYPE_FLOAT32) {
        self->f32 = new_value->f32;
    } else if (datatype == DATATYPE_FLOAT64) {
        self->f64 = new_value->f64;
    } else if (datatype == DATATYPE_UINT64) {
        self->u64 = new_value->u64;
    } else if (datatype == DATATYPE_UINT32) {
        self->u32 = new_value->u32;
    } else if (datatype == DATATYPE_UINT16) {
        self->u16 = new_value->u16;
    } else if (datatype == DATATYPE_UINT8) {
        self->u8 = new_value->u8;
    } else if (datatype == DATATYPE_INT64) {
        self->i64 = new_value->i64;
    } else if (datatype == DATATYPE_INT32) {
        self->i32 = new_value->i32;
    } else if (datatype == DATATYPE_INT16) {
        self->i16 = new_value->i16;
    } else if (datatype == DATATYPE_INT8) {
        self->i8 = new_value->i8;
    } else if (datatype == DATATYPE_OPT) {
        self->opt = new_value->opt;
    } else if (datatype == DATATYPE_BOOL) {
        self->bit = new_value->bit;
    } else if (datatype == DATATYPE_OPT) {
        self->opt = new_value->opt;
    } else if (datatype_is_str(datatype)) {
        self->str = new_value->str;
    } else if (datatype_is_ptr(datatype)) {
        self->ptr = new_value->ptr;
    } else {
        return error(CODE_INVALID_TYPE, "primitive_value_set: datatype is not supported for set operation: %i", datatype);
    }

    return CODE_SUCCESS;
}

code_t primitive_value_clamp(primitive_value_t *self, primitive_range_t *range, datatype_t datatype) {
    if (datatype == DATATYPE_FLOAT32) {
        self->f32 = clampf(self->f32, range->min.f32, range->max.f32);
    } else if (datatype == DATATYPE_FLOAT64) {
        self->f64 = clampd(self->f64, range->min.f64, range->max.f64);
    } else if (datatype == DATATYPE_UINT64) {
        self->u64 = clampu64(self->u64, range->min.u64, range->max.u64);
    } else if (datatype == DATATYPE_UINT32) {
        self->u32 = clampu32(self->u32, range->min.u32, range->max.u32);
    } else if (datatype == DATATYPE_UINT16) {
        self->u16 = clampu16(self->u16, range->min.u16, range->max.u16);
    } else if (datatype == DATATYPE_UINT8) {
        self->u8 = clampu8(self->u8, range->min.u8, range->max.u8);
    } else if (datatype == DATATYPE_INT64) {
        self->i64 = clamp64(self->i64, range->min.i64, range->max.i64);
    } else if (datatype == DATATYPE_INT32) {
        self->i32 = clamp32(self->i32, range->min.i32, range->max.i32);
    } else if (datatype == DATATYPE_INT16) {
        self->i16 = clamp16(self->i16, range->min.i16, range->max.i16);
    } else if (datatype == DATATYPE_INT8) {
        self->i8 = clamp8(self->i8, range->min.i8, range->max.i8);
    } else {
        return error(CODE_INVALID_TYPE, "primitive_value_clamp: datatype is not supported for clamp operation: %i", datatype);
    }
    return CODE_SUCCESS;
}