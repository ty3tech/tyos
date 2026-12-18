#include "t3/modules/tsh/module.h"
#include "t3/sys/modules.h"


// Three small modules to try the life of a module at run time with (`run`, `kill`,
// `lsmod` in tsh). They are registered for manual start, so nothing runs at boot.
//
//   hello   logs a line a second, three times, then ends itself with CODE_SUCCESS
//   crash   fails in its update after a second: the scheduler ends it with that code
//   idle    runs until it is killed
//
// They are test fixtures and can go once real programs exist. They also show the shape of
// a module that keeps its state in its instance: everything is reached through
// `self->impl`, there are no global variables besides the instances themselves.
//
// They write to the log (UART0), not to the cli: a module has no output stream of its
// own yet.

#define DEMO_ID_HELLO 0x7473d001
#define DEMO_ID_CRASH 0x7473d002
#define DEMO_ID_IDLE 0x7473d003

typedef enum {
    DEMO_HELLO,
    DEMO_CRASH,
    DEMO_IDLE,
} demo_kind_t;

typedef struct {
    module_t base;
    demo_kind_t kind;
    const char *name;
    // state of one run
    ticks_t next;
    int count;
} demo_module_t;

static code_t __demo_init(module_t *self, module_reg_t *reg) {
    demo_module_t *demo = (demo_module_t *)self->impl;
    demo->count = 0;
    demo->next = 0;
    return CODE_SUCCESS;
}

static code_t __demo_start(module_t *self) {
    demo_module_t *demo = (demo_module_t *)self->impl;
    demo->next = get_ticks() + time_convert(1, TIME_PREC_S, TIME_PREC_TICKS);
    info("%s: started", demo->name);
    return CODE_SUCCESS;
}

static code_t __demo_update(module_t *self) {
    demo_module_t *demo = (demo_module_t *)self->impl;

    // an update does a small step and returns, it never waits
    if (get_ticks() < demo->next) {
        return CODE_SUCCESS;
    }
    demo->next += time_convert(1, TIME_PREC_S, TIME_PREC_TICKS);
    demo->count++;

    if (demo->kind == DEMO_HELLO) {
        info("hello: %d of 3", demo->count);
        if (demo->count >= 3) {
            // done: ask to be ended with an exit code
            return module_exit(self, CODE_SUCCESS);
        }
    } else if (demo->kind == DEMO_CRASH) {
        return error(CODE_OPERATION_FAIL, "crash: failing on purpose");
    }
    return CODE_SUCCESS;
}

static code_t __demo_stop(module_t *self) {
    demo_module_t *demo = (demo_module_t *)self->impl;
    info("%s: stop handler", demo->name);
    return CODE_SUCCESS;
}

static code_t __demo_dispose(module_t *self) {
    demo_module_t *demo = (demo_module_t *)self->impl;
    info("%s: dispose handler", demo->name);
    return CODE_SUCCESS;
}

static code_t __demo_load(module_t *self) {
    self->init = __demo_init;
    self->start = __demo_start;
    self->update = __demo_update;
    self->stop = __demo_stop;
    self->dispose = __demo_dispose;
    return CODE_SUCCESS;
}

#define DEMO_MODULE(_var, _name, _id, _kind) \
    static demo_module_t _var = { \
        .base = { debug_name_init(_name) .id = _id, .impl = &_var, .load = __demo_load }, \
        .kind = _kind, \
        .name = _name, \
    }

DEMO_MODULE(__hello, "hello", DEMO_ID_HELLO, DEMO_HELLO);
DEMO_MODULE(__crash, "crash", DEMO_ID_CRASH, DEMO_CRASH);
DEMO_MODULE(__idle, "idle", DEMO_ID_IDLE, DEMO_IDLE);

static void __register_demo_modules(void *args) {
    module_register((module_reg_t){ .module = &__hello.base, .name = "hello", .manual_start = true });
    module_register((module_reg_t){ .module = &__crash.base, .name = "crash", .manual_start = true });
    module_register((module_reg_t){ .module = &__idle.base, .name = "idle", .manual_start = true });
}

STARTUP_TASK(__register_demo_modules, PRIORITY_MIN, NULL);
