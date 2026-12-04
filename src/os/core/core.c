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

// The name of a result code, as it is written in the source ("CODE_TIMEOUT"), or "?"
// for a value that is not one. Made from the same lists as the enum (types.h), so
// every code has its name without anything to keep up to date.
//
// The names cost about 2 KB of flash. Build with CFG_CORE_CODE_NAMES=0 to leave them
// out: every code is "?" then, as it was before.
#ifndef CFG_CORE_CODE_NAMES
#define CFG_CORE_CODE_NAMES 1
#endif

const char *code_to_string(code_t os_code) {
#if CFG_CORE_CODE_NAMES
    #define __CODE_NAME_CASE(_name) case _name: return #_name;
    switch (os_code) {
        CODE_FAILURE_LIST(__CODE_NAME_CASE)
        CODE_NON_FAILURE_LIST(__CODE_NAME_CASE)
        case CODE_ERROR: return "CODE_ERROR";
        case CODE_SUCCESS: return "CODE_SUCCESS";
        default: break;
    }
    #undef __CODE_NAME_CASE
#endif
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

// ---- the trace of an error on its way up ----
//
// A failure is usually passed on by every function between where it happened and
// where it is dealt with: try_fail(inner()) in one, try_fail(middle()) in its caller,
// and so on. Each of those ends up in handle_error_code with the same code. The first
// gets the full error block. The ones after it are the same error one level further
// up, and get a single line:
//
//     [ERROR]:   at frame_buf_write_to_display (.../frame_buf.c:262)
//
// Together the lines are the path the error took: a stack trace of the functions that
// use the try macros, with nothing from the port or the compiler needed.
//
// There is no link between two calls of handle_error_code, so "the same error one
// level up" is worked out from three things that are all true when an error is
// passed on, and rarely all true otherwise:
//  - it is the same code.
//  - the stack is shallower than at the previous report. this is what tells an error
//    being passed up from the same error happening again (a loop that fails on every
//    pass reports from the same depth or deeper, and gets a full block every time).
//    depth is the address of a stack frame, so this assumes the stack grows towards
//    lower addresses, as it does on every port so far (CFG_CORE_STACK_GROWS_UP for
//    one where it doesn't).
//  - no try() has succeeded further up the stack since. a function that deals with
//    the error and carries on does that, and it ends the trace. successes at the same
//    depth or deeper don't: those are the cleanup a function does before it passes
//    the error on, and the log code printing the report itself.
// A wrong guess only changes how much is printed: a block where a line would have
// done, or the other way round. The code that is returned is never affected.
//
// One state for the whole system, not per core or per interrupt level. An error in an
// interrupt in the middle of a trace starts a new block, and so does the rest of the
// interrupted trace.
#ifndef CFG_CORE_ERROR_TRACE
#define CFG_CORE_ERROR_TRACE 1
#endif

static struct {
    bool open;
    code_t code;
    uintptr_t frame;
} __error_trace;

// true when frame is further up the stack (closer to main) than the last report
static bool __error_trace_is_above(uintptr_t frame) {
#if defined(CFG_CORE_STACK_GROWS_UP) && CFG_CORE_STACK_GROWS_UP
    return frame < __error_trace.frame;
#else
    return frame > __error_trace.frame;
#endif
}

// true when this failure is one that was already reported, a level further down
static bool __error_trace_continues(code_t code, uintptr_t frame) {
#if CFG_CORE_ERROR_TRACE
    bool continues = __error_trace.open && __error_trace.code == code && __error_trace_is_above(frame);

    __error_trace.open = true;
    __error_trace.code = code;
    __error_trace.frame = frame;

    return continues;
#else
    return false;
#endif
}

WEAK code_t handle_error_code(code_t result, int native_err, bool panic_on_err, catch_t catch, 
    void *stack_ptr, const char_t *file, int line, 
    const char_t *function, const char_t *expression) {
    if (!FAILURE) {
        // see "the trace of an error on its way up" above
        if (__error_trace.open && __error_trace_is_above((uintptr_t)__builtin_frame_address(0))) {
            __error_trace.open = false;
        }
    }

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
        // this function's own frame stands in for the caller's: it is a fixed step
        // below it, so the two compare the same way from one call to the next
        if (__error_trace_continues(result, (uintptr_t)__builtin_frame_address(0)) && !panic_on_err) {
            log_error(&LOG_CONFIG(.print_severity = false), result, "  at %s (%s:%d)", function, file, line);
            return result;
        }

        if (panic_on_err) {
            // the last thing this system prints, so it gets the banner
            heading1("BEGIN handle_error_code");
            hal_sys_panic(result, "handle_error_code failed at 0x%p\nos_code=%d (%s), native_code=%d (%s)\nfile: \"%s %d:1\"\nfunc: %s\nexpression: %s\n", 
                stack_ptr,
                result, code_to_string(result), native_err, hal_code_to_string(native_err),
                file, line, function, expression);
            heading2("END handle_error_code");
        } else {
            // no banner around it: the "at" lines of the trace follow this report, and
            // there is no telling here which of them is the last, so nothing could
            // mark the end. the report starts with the code's name and the trace lines
            // are indented under it, which is enough to see what belongs together.
            error(result, "%s (%d) in %s\n    expression: %s\n    file: %s:%d\n    native_code=%d (%s), returns to 0x%p",
                code_to_string(result), result, function, expression, file, line,
                native_err, hal_code_to_string(native_err), stack_ptr);
        }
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


len_t primitive_value_print(primitive_value_t *value, datatype_t datatype, char *buf, size_t buf_len) {
    if (value == NULL || buf == NULL || buf_len == 0) {
        error(CODE_NULL_REF, "primitive_value_print: value or buf is NULL or buf_len is 0");
        return 0;
    }

    if (datatype_is_null(datatype)) {
        return snprintf(buf, buf_len, "null");
    } else if (datatype_is_str(datatype)) {
        if (value->str == NULL) {
            return snprintf(buf, buf_len, "null");
        } else {
            return snprintf(buf, buf_len, "%s", value->str);
        }
    } else if (datatype_is_ptr(datatype)) {
        return snprintf(buf, buf_len, "%p", value->ptr);
    } else {
        switch (datatype) {
            case DATATYPE_NULL:
                return snprintf(buf, buf_len, "null");
            case DATATYPE_STRING:
                if (value->str == NULL) {
                    return snprintf(buf, buf_len, "null");
                } else {
                    return snprintf(buf, buf_len, "%s", value->str);
                }
            case DATATYPE_BOOL:
                return snprintf(buf, buf_len, "%s", value->bit ? "true" : "false");
            case DATATYPE_OPT:
                if (opt_is_null(&value->opt)) {
                    return snprintf(buf, buf_len, "opt(null)");
                } else if (opt_is_true(&value->opt)) {
                    return snprintf(buf, buf_len, "opt(true)");
                } else if (opt_is_false(&value->opt)) {
                    return snprintf(buf, buf_len, "opt(false)");
                } else {
                    error(CODE_INVALID_VALUE, "primitive_value_print: invalid opt value, not null, true or false");
                    return 0;
                }
            case DATATYPE_INTEGER:
                return snprintf(buf, buf_len, "%d", value->i32);
            case DATATYPE_UINT:
                return snprintf(buf, buf_len, "%u", value->u32);
            case DATATYPE_INT8:
                return snprintf(buf, buf_len, "%d", value->i8);
            case DATATYPE_UINT8:
                return snprintf(buf, buf_len, "%u", value->u8);
            case DATATYPE_INT16:
                return snprintf(buf, buf_len, "%d", value->i16);
            case DATATYPE_UINT16:
                return snprintf(buf, buf_len, "%u", value->u16);
            case DATATYPE_INT32:
                return snprintf(buf, buf_len, "%d", value->i32);
            case DATATYPE_UINT32:
                return snprintf(buf, buf_len, "%u", value->u32);
            case DATATYPE_INT64:
                return snprintf(buf, buf_len, "%li", value->i64);
            case DATATYPE_UINT64:
                return snprintf(buf, buf_len, "%lu", value->u64);
            case DATATYPE_FLOAT32:
                return snprintf(buf, buf_len, "%.2f", value->f32);
            case DATATYPE_FLOAT64:
                return snprintf(buf, buf_len, "%.2lf", value->f64);
            default:
                return 0; // Unsupported datatype
        }
    }
}

len_t len(void *parray, size_t item_size) {
    len_t i = 0;
    void *pitem = parray;
    while (pitem != NULL) {
        i++;
        pitem = (char *)pitem + item_size;
    }
    return i;
}
