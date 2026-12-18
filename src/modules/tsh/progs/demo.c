#include "t3/modules/tsh/module.h"
#include "t3/sys/modules.h"


// Five small modules to try the life of a module at run time with (their name, `run`,
// `kill`, `lsmod` in tsh). They are registered for manual start, so nothing runs at boot.
//
//   hello [N]   writes a line a second, N times (3 without N), then ends itself with
//               CODE_SUCCESS
//   count       reads its input to the end, then writes how many lines and bytes it was
//   leak        every second takes 64 bytes with proc_alloc (its own, freed when it
//               ends) and 100 bytes with MALLOC that it never frees, until it is killed.
//               shows what is cleaned up after a module and what is only reported.
//   crash   fails in its update after a second: the scheduler ends it with that code
//   idle    runs until it is killed (or Ctrl-C in the foreground)
//   shout   writes back what it reads from its input in capitals, until a line with
//           only "q" or the end of its input
//
// They are test fixtures and can go once real programs exist. They also show the shape of
// a module that keeps its state in its instance: everything is reached through
// `self->impl`, there are no global variables besides the instances themselves.
//
// What they have to say goes to their `out` stream (proc_println), which is the terminal
// of the shell that started them.

#define DEMO_ID_HELLO 0x7473d001
#define DEMO_ID_CRASH 0x7473d002
#define DEMO_ID_IDLE 0x7473d003
#define DEMO_ID_SHOUT 0x7473d004
#define DEMO_ID_COUNT 0x7473d005
#define DEMO_ID_LEAK 0x7473d006

typedef enum {
    DEMO_HELLO,
    DEMO_CRASH,
    DEMO_IDLE,
    DEMO_SHOUT,
    DEMO_COUNT,
    DEMO_LEAK,
} demo_kind_t;

typedef struct {
    module_t base;
    demo_kind_t kind;
    const char *name;
    // state of one run
    ticks_t next;
    int count;
    // shout: the line being read
    char line[32];
    len_t line_len;
    // hello: how many lines. count: what was read so far.
    int limit;
    len_t lines;
    len_t bytes;
} demo_module_t;

static code_t __demo_init(module_t *self, module_reg_t *reg) {
    demo_module_t *demo = (demo_module_t *)self->impl;
    demo->count = 0;
    demo->next = 0;
    demo->line_len = 0;
    demo->lines = 0;
    demo->bytes = 0;

    // the arguments are there from init on. argument 0 is the name.
    demo->limit = 3;
    if (demo->kind == DEMO_HELLO) {
        const char *arg = proc_arg(self->proc, 1, NULL);
        if (arg != NULL) {
            demo->limit = atoi(arg);
            if (demo->limit < 1 || demo->limit > 60) {
                proc_eprintln(self->proc, "hello: '%s' is not a number of lines from 1 to 60", arg);
                return CODE_INVALID_PARAM;
            }
        }
    }
    return CODE_SUCCESS;
}

static code_t __demo_start(module_t *self) {
    demo_module_t *demo = (demo_module_t *)self->impl;
    demo->next = get_ticks() + time_convert(1, TIME_PREC_S, TIME_PREC_TICKS);
    info("%s: started", demo->name);
    if (demo->kind == DEMO_SHOUT) {
        // not part of its output: this must not end up in a pipe
        proc_eprintln(self->proc, "shout: type a line, q to quit");
    }
    return CODE_SUCCESS;
}

// reads what has been typed since the last update, a line at a time
static code_t __shout_update(module_t *self, demo_module_t *demo) {
    char c;
    while (proc_read(self->proc, &c, 1) == 1) {
        if (c != '\n') {
            if (demo->line_len < sizeof(demo->line) - 1) {
                demo->line[demo->line_len++] = (c >= 'a' && c <= 'z') ? (c - 'a' + 'A') : c;
            }
            continue;
        }
        demo->line[demo->line_len] = '\0';
        demo->line_len = 0;
        if (strcmp(demo->line, "Q") == 0) {
            return module_exit(self, CODE_SUCCESS);
        }
        // a failure here means nobody reads the output any more: that ends the module
        try_fail(proc_println(self->proc, "%s!", demo->line));
    }

    // nothing to read is normal. the end of the input is the end of the work.
    if (proc_in_ended(self->proc)) {
        return module_exit(self, CODE_SUCCESS);
    }
    if (self->proc->in == NULL) {
        proc_eprintln(self->proc, "shout: no input");
        return module_exit(self, CODE_NO_DATA);
    }
    return CODE_SUCCESS;
}

static code_t __count_update(module_t *self, demo_module_t *demo) {
    char buf[32];
    vlen_t n;
    while ((n = proc_read(self->proc, buf, sizeof(buf))) > 0) {
        demo->bytes += n;
        for (vlen_t i = 0; i < n; i++) {
            if (buf[i] == '\n') {
                demo->lines++;
            }
        }
    }

    if (proc_in_ended(self->proc) || self->proc->in == NULL) {
        try_fail(proc_println(self->proc, "%u lines, %u bytes", (unsigned int)demo->lines, (unsigned int)demo->bytes));
        return module_exit(self, CODE_SUCCESS);
    }
    return CODE_SUCCESS;
}

static code_t __demo_update(module_t *self) {
    demo_module_t *demo = (demo_module_t *)self->impl;

    if (demo->kind == DEMO_SHOUT) {
        return __shout_update(self, demo);
    } else if (demo->kind == DEMO_COUNT) {
        return __count_update(self, demo);
    }

    // an update does a small step and returns, it never waits
    if (get_ticks() < demo->next) {
        return CODE_SUCCESS;
    }
    demo->next += time_convert(1, TIME_PREC_S, TIME_PREC_TICKS);
    demo->count++;

    if (demo->kind == DEMO_HELLO) {
        try_fail(proc_println(self->proc, "hello: %d of %d", demo->count, demo->limit));
        if (demo->count >= demo->limit) {
            // done: ask to be ended with an exit code
            return module_exit(self, CODE_SUCCESS);
        }
    } else if (demo->kind == DEMO_CRASH) {
        return error(CODE_OPERATION_FAIL, "crash: failing on purpose");
    } else if (demo->kind == DEMO_LEAK) {
        void *own = proc_alloc(self->proc, 64);
        void *lost = MALLOC(100);
        try_fail(proc_println(self->proc, "leak: took 64 bytes of its own (%p) and 100 it will not free (%p)", own, lost));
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
DEMO_MODULE(__shout, "shout", DEMO_ID_SHOUT, DEMO_SHOUT);
DEMO_MODULE(__count, "count", DEMO_ID_COUNT, DEMO_COUNT);
DEMO_MODULE(__leak, "leak", DEMO_ID_LEAK, DEMO_LEAK);

static void __register_demo_modules(void *args) {
    module_register((module_reg_t){ .module = &__hello.base, .name = "hello", .manual_start = true });
    module_register((module_reg_t){ .module = &__crash.base, .name = "crash", .manual_start = true });
    module_register((module_reg_t){ .module = &__idle.base, .name = "idle", .manual_start = true });
    module_register((module_reg_t){ .module = &__shout.base, .name = "shout", .manual_start = true });
    module_register((module_reg_t){ .module = &__count.base, .name = "count", .manual_start = true });
    module_register((module_reg_t){ .module = &__leak.base, .name = "leak", .manual_start = true });
}

STARTUP_TASK(__register_demo_modules, PRIORITY_MIN, NULL);
