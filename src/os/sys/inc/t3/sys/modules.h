#pragma once

#include "t3/core.h"
#include "t3/sys/core.h"
#include "t3/sys/proc.h"
#include "t3/core/stream.h"
#include "t3/containers/array.h"
#include "t3/nullable.h"
#include "t3/core/time.h"


#if OS_CAPS(SYS_MODULES)


typedef unsigned int mod_id_t;

typedef enum {
    MOD_STATE_UNLOADED,
    MOD_STATE_INITIALIZED,
    MOD_STATE_DISABLED,
    MOD_STATE_IDLE,
    MOD_STATE_RUNNING,
    MOD_STATE_PAUSED,
    MOD_STATE_HALTED,
    // the module is in an error state and cannot be used without intervention
    MOD_STATE_ERROR,
} module_state_t;

typedef enum {
    MOD_ACTION_INIT,
    MOD_ACTION_START,
    MOD_ACTION_UPDATE,
    MOD_ACTION_PAUSE,
    MOD_ACTION_RESUME,
    MOD_ACTION_STOP,
    MOD_ACTION_DISPOSE,
} module_action_t;

typedef enum {
    MOD_REQ_GPIO,
    MOD_REQ_SPI,
    MOD_REQ_I2C,
    MOD_REQ_UART,
    MOD_REQ_ADC,
} module_requirement_type_t;

typedef struct __module_requirement {
    debug_name()
    id32_t req_id;
    module_requirement_type_t req_type;
    inst_num_t req_count;
    bool is_optional;
    inst_num_t *default_values;
    struct __module_requirement *sub_reqs;
} module_requirement_t;

typed_array_def(module_requirement, module_requirement)

typedef struct {
    id32_t req_id;
    inst_num_t *values;
} module_init_param_t;

typed_array_def(module_init_param, module_init_param)


/*
 * One entry of the module registry: a module that is part of this firmware, and how it
 * is started. The registry stays for as long as the system runs, see module_find.
 */
typedef struct __module_reg {
    module_init_param_t init_params;
    struct __module *module;
    proc_t *proc;
    nullable_uint8_t requested_core;
    // the name the module is started by (`run NAME` in tsh). NULL: its debug name.
    const char *name;
    // false: loaded and started at boot, like every module before there was a choice.
    // true: only registered, it runs when something calls module_launch.
    bool manual_start;
#if OS_CAPS(CORE_TIME)
    nullable_ticks_t init_delay;
    nullable_ticks_t start_delay;
#endif
} module_reg_t;


typedef struct __module {
    debug_name();
    mod_id_t id;
    void *impl;
    struct __sys *sys;
    module_state_t state;
    module_requirement_t *requirements;
    proc_t *proc;
    // Every handler gets the module it is called for, so that a module finds its state
    // through `self` (usually `self->impl`) and not in global variables. That is what
    // lets one module run as more than one instance later, see docs/runtime-modules.md.
    code_t(*load)(struct __module *self);
    code_t(*init)(struct __module *self, module_reg_t *reg);
    code_t(*start)(struct __module *self);
    code_t(*update)(struct __module *self);
    code_t(*stop)(struct __module *self);
    code_t(*enable)(struct __module *self, bool enable);
    code_t(*dispose)(struct __module *self);
    code_t(*get_comm_streams)(struct __module *self, stream_t **send, stream_t **recv);
} module_t;


code_t module_register(module_reg_t reg);

/*
 * The registry and the life of a module at run time. See docs/runtime-modules.md.
 *
 * A module is the program, the process it gets when it is launched is the running
 * instance. module_launch loads and initializes a registered module and hands its process
 * to the scheduler, which starts it on the next frame. A module ends by calling
 * module_exit on itself with an exit code, by a failed update, or because something else
 * calls module_exit on it. Its stop and dispose handlers run, `proc->on_exit` is emitted
 * with the code in `proc->retval`, and it can be launched again.
 */
// number of registered modules, and the entry at an index (NULL if out of range)
len_t module_registered_count();
const module_reg_t *module_get_reg(index_t index);
// the name a module is found by
const char *module_get_name(const module_reg_t *reg);
// the registered module with that name, or NULL
struct __module *module_find(const char *name);
// true from a successful launch until the module has ended
bool module_is_loaded(struct __module *self);
// What a module is launched with. Everything is optional.
typedef struct {
    // arguments, copied. argv[0] should be the name the module was called by. The module
    // reads them with proc_arg(self->proc, i, def) from its init on.
    int argc;
    char **argv;
    // standard streams of its process. NULL: the one of the calling process.
    stream_t *in;
    stream_t *out;
    stream_t *err;
} module_launch_t;

/**
 * Start a registered module that is not running. Must be called in task context on the
 * core the module runs on (core 0 unless it asked for another).
 * @opts: arguments and streams, or NULL
 * @return CODE_INVALID_STATE if it is already loaded, or the failure of its load or init
 */
code_t module_launch(struct __module *self, const module_launch_t *opts);
/**
 * Ask a running module to end with an exit code. It ends on the next pass of the
 * scheduler, not inside this call.
 */
code_t module_exit(struct __module *self, code_t exit_code);

code_t load_registered_modules(struct __sys *sys);
code_t start_registered_modules();
void update_loaded_modules();
code_t module_sys_action(struct __sys *sys, module_action_t action);

code_t module_init(module_t *self, sys_t *sys, module_reg_t *reg);
code_t module_start(module_t *self);
code_t module_update(module_t *self);
code_t module_pause(module_t *self);
code_t module_resume(module_t *self);
code_t module_stop(module_t *self);
code_t module_enable(module_t *self, bool enable);
code_t module_dispose(module_t *self);
code_t module_get_comm_streams(module_t *self, stream_t **send, stream_t **recv);

module_init_param_t *array_get_mod_init_param(array_t *self, index_t index);

#endif