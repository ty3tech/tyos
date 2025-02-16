#include "t3_common.h"
#include "t3/core.h"
#include "t3/core/time.h"
#include "t3/core/log.h"
#include "t3/core/containers/hashtable.h"
#include <stdarg.h>
#include <string.h>



code_t _os_code;
int _native_code;
const char STR_TERM = '\0';

WEAK void hal_nop(void) {
    asm volatile("nop");
}

void nop(void) {
    hal_nop();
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
            panic("handle_error_code failed at %p    %pos_code=0x%x (%s), native_code=0x%x (%s)\nfile: \"%s %d:1\"\nfunc: %s\nexpression: %s\n", 
                stack_ptr, __builtin_return_address(0),
                result, code_to_string(result), native_err, hal_code_to_string(native_err),
                file, line, function, expression);
        } else {
            error(result, "handle_error_code failed at %p    %pos_code=0x%x (%s), native_code=0x%x (%s)\nfile: \"%s %d:1\"\nfunc: %s\nexpression: %s\n", 
                stack_ptr, __builtin_return_address(0),
                result, code_to_string(result), native_err, hal_code_to_string(native_err),
                file, line, function, expression);
        }
        heading2("END handle_error_code");
    }

    return result;
}

WEAK void panic(const char_t *msg, ...) {
    va_list valist;
    va_start(valist, msg);
    panicv(msg, valist);
    va_end(valist);
}

void panicv(const char_t *msg, va_list valist) {
    error(CODE_PANIC, "!!!!!!!!!! [PANIC] !!!!!!!!!!");
    error(CODE_PANIC, (char *)msg, valist);
    error(CODE_PANIC, "!!!!!!!!!! [PANIC] !!!!!!!!!!");

    hal_panic();
}

WEAK void hal_panic() {
    while (1) {
        hal_nop();
    }
}