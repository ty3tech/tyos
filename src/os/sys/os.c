#include "t3/core.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/io/cpu.h"
#include "t3/sys/modules.h"
#include "t3/sys/thread.h"
#include "t3/sys/actors.h"
#include "t3/io/irq.h"
#include "t3/containers/linklist.h"
#include "t3/containers/arraylist.h"


struct __sys sys;
proc_t main_proc;
thread_t *main_thread;
jmp_t ex_main;
static arraylist_t *__modreg = NULL;
static len_t __loaded_mod_count = 0;

static void __exec_timed_funcs(frame_t frame);
static void __exec_frame_funcs(frame_t frame);


volatile static void __module_register(void *args) {
    if (__modreg == NULL) {
        __modreg = arraylist_create(DATATYPE_OBJECT, 2, true);
    }

    // clone a copy of the module registration so it doesn't get overwritten
    // we will free it when done initializing
    // TODO: the reason for the allocs here so that the registration data can be freed 
    // after the module is loaded. if we declare it ahead of time, it will take space in memory forever
    // so it's a tradeoff between memory and speed
    module_reg_t *reg = (module_reg_t *)args;
    
    arraylist_add(__modreg, reg);

    debug("registered module %x", reg->module->id);
}

void module_register(module_reg_t reg) {
    module_reg_t *sreg = mem.alloc(sizeof(module_reg_t));
    *sreg = reg;
    add_startup_task(__module_register, PRIORITY_MIN, "module_register", sreg);
}

#if OS_LOG_FRAMES
static void *__on_log_write(event_t *event, void *sender, void *args) {
    log_writer_t *log = (log_writer_t *)args;
    if (log->log_counter == 0) {
        debug("[++++++++++++++++++ BEGIN FRAME %u ++++++++++++++++++]", sys.clk.cur_frame);
        indent(1);
    }
}
#endif

static void __load_module(void *value, index_t i, void *args) {
    module_reg_t *reg = (module_reg_t *)value;
    module_t *module = reg->module;

    debug("loading module %s", module->debug_name);
    
    module->sys = &sys;
    code_t result = module->load();
    if (FAILURE) {
        error(result, "failed to load module %s", module->debug_name);
    }

    if (reg->init_delay.has_value) {
        // TODO: delayed loading
    }

    // TODO: arraylist
    sys.modules[i] = module;

    module_init(module, &sys);

    stream_t *comm_send, *comm_receive;
    code_t code = module_get_comm_streams(module, &comm_send, &comm_receive);

    if (code != CODE_SUCCESS) {
        // this should fail eventually when all modules have comm
        warn("failed to get comm streams from module with code: %i", code);
    } else {
        syscomm_add_module(&sys.comm, module, comm_send, comm_receive);
    }

    __loaded_mod_count++;

    __modreg->base.mem->try_free(reg);
}

static code_t __load_modules() {
    debug("loading registered modules");

    if (__modreg == NULL || __modreg->count == 0) {
        return error(CODE_INVALID_STATE, "no modules registered");
    }

    if (__modreg->count != REGISTERED_MODULES_COUNT) {
        error(CODE_INVALID_STATE, "%u modules registered, expected %u", __modreg->count, REGISTERED_MODULES_COUNT);
    }
    
    sys.modules = mem.alloc(sizeof(module_t*) * __modreg->count);
    arraylist_foreach(__modreg, __load_module, NULL);

    debug("successfully loaded %u modules", __loaded_mod_count);

    __modreg->base.mem->try_free(__modreg);
    __modreg = NULL;

    return CODE_SUCCESS;
}

void os_switch_context(inst_num_t core_num) {

}

ticks_t get_ticks() {
    // override base get_ticks, which returns hal_get_ticks, with the ticks from the system clock
    // this ensures nothing gets ticks that are ahead of the current system clock which is updated
    // every frame
    return sys.clk.ticks;
}

#ifndef OS_LONG_FRAME_TICKS
#if CFG_SYS_SYSTICK_ENABLED
#define OS_LONG_FRAME_TICKS (CFG_SYS_UPDATE_INTERVAL_MS * 1000 * 1000 * 2)
#else
#define OS_LONG_FRAME_TICKS 500000
#endif
#endif

static void __os_begin_frame() {
    indent_to(0);
    stopwatch_update(&sys.clk);

    if (sys.clk.elapsed_ticks > OS_LONG_FRAME_TICKS) {
        warn("frame %lu took %lu ticks to complete", sys.clk.cur_frame, sys.clk.elapsed_ticks);
    }

    __exec_frame_funcs(sys.clk.cur_frame);
    __exec_timed_funcs(sys.clk.cur_frame);
}

static void __os_end_frame() {
#ifdef REPORT_FRAME_ALLOCS
    mem_update_frame(sys.clk.cur_frame);
#endif

#if OS_LOG_FRAMES
    if (def_log.log_counter > 0) {
        indent(-1);
        debug("[------------------ END FRAME %u ------------------]\r\n", sys.clk.cur_frame);

        def_log.log_counter = 0;
    }
#endif
}



static void __os_update() {
    static uint8_t i;
    
    if (sys.state == OS_STATE_PAUSED) {
        nop();
    } else if (sys.state == OS_STATE_SLEEPING) {
        sleep_ticks(100);
    } else {
        sys.frame++;
#if CFG_USR_THREADING_ENABLED
        if (thread_scheduler_update(thread_scheduler_current())) {
            port_switch_context();
        }
#endif
        mem_update_frame(sys.frame);

        __os_begin_frame();
#if CFG_SYS_SYSCOMM_ENABLED
        syscomm_update(&sys.comm);
#endif  
        for (i = 0; i < __loaded_mod_count; i++) {
            module_update(sys.modules[i]);
        }

        __os_end_frame();
    }
}

static code_t __sys_proc_exit(proc_t *proc) {
    // TODO: graceful shutdown/restart? do what?
    if (main_proc.proc_dispose != NULL) {
        return main_proc.proc_dispose(&main_proc);
    }
    return CODE_SUCCESS;
}

static code_t __sys_proc_update(proc_t *proc) {
    __os_update();
    return CODE_SUCCESS;
}

__initializer__(logging,
    __initialize__(atomic_ops);
    __initialize__(hal_logging);
    log_init(&def_log, true, &sys.clk, NULL);
)

// __attribute__((constructor))
// void init_logging() {
// #if OS_CAPS_CORE_LOG
//     hal_init_logging();
//     log_init(true, &sys.clk, NULL);
// #if OS_LOG_FRAMES
//     event_subscribe(&def_log.on_before_write, &__on_log_write);
// #endif
// #endif
//     debug("logging initialized");
// }
// STARTUP_TASK(__init_logging, 1);


typedef struct {
    void (*task)(void *args);
    priority_t priority;
    char *name;
    void *args;
} startup_task_t;

static linklist_t *__startup_tasks = NULL;
static int __startup_task_count = 0;

void add_startup_task(void(*task)(void *args), priority_t priority, char *name, void *args) {
    if (__startup_tasks == NULL) {
        __startup_tasks = linklist_create(16, true);
        if (__startup_tasks == NULL) {
            fatal(CODE_ALLOC_FAIL, "failed to create startup tasks list");
            return;
        }
    }

    startup_task_t *task_entry = mem.alloc(sizeof(startup_task_t));
    if (task_entry == NULL) {
        raise_error_msg("failed to allocate memory for startup task");
        return;
    }

    task_entry->task = task;
    task_entry->priority = priority;
    task_entry->name = name;
    task_entry->args = args;

    linked_item_t *item = __startup_tasks->head;
    linked_item_t *prev = NULL;

    while (item != NULL && item->base.value != NULL) {
        if (task_entry->priority < ((startup_task_t *)item->base.value)->priority) {
            break;
        }
        prev = item;
        item = item->next;
    }

    if (prev == NULL) {
        linklist_insert_before(__startup_tasks, __startup_tasks->head, task_entry);
    } else {
        linklist_insert_after(__startup_tasks, prev, task_entry);
    }

    // debug("added startup task %i '%s' addr %p with priority %d", 
    //     __startup_task_count, task_entry->name, task, task_entry->priority);

    __startup_task_count++; 
}

static void __run_startup_tasks() {
    int i = 0;
    linked_item_t *item = __startup_tasks->head;
    while (item != NULL) {
        startup_task_t *task = (startup_task_t *)item->base.value;
        if (task == NULL) {
            break;
        }
        // debug("executing startup task %i '%s' addr %p with priority %d", 
        //     i, task->name, task->task, task->priority);
        task->task(task->args);
        item = item->next;
        mem.free(task);
        i++;
    }

    linklist_dispose(__startup_tasks);
    __startup_tasks = NULL;

    // debug("startup tasks completed, executed %i", i);
}

code_t os_init(proc_handler_t main_exit) {
    __run_startup_tasks();
    
    // init memory tracking
    mem_update_frame(0);

    code_t result = CODE_SUCCESS;
    sys.state = OS_STATE_STARTING;
    sys.id = SYSENV;

    main_proc.id = MAIN_PROC_ID;
    main_proc.impl = NULL;
    main_proc.proc_init = NULL;
    main_proc.proc_update = __sys_proc_update;
    main_proc.proc_dispose = __sys_proc_exit;
    main_proc.state = PROC_STATE_INIT;
    main_proc.retval = CODE_SUCCESS;

    hal_time_init();
    hal_sys_init();

#if CFG(THREADING_ENABLED)
    thread_schedulers_init();
    main_thread = thread_create(THREAD_PRIORITY_MIN, &main_proc, NULL);

    port_start_first_task();
#endif

    stopwatch_init(&sys.clk, TIME_PREC_S, true);

#if CFG(SYSTICK_ENABLED)
    debug("enabling systick update routine at %ims", CFG_SYS_UPDATE_INTERVAL_MS);
    hal_systick_enable(__os_update, to_ticks(CFG_SYS_UPDATE_INTERVAL_MS, TIME_PREC_MS));
#endif

    debug("initializing board");
    sys.board = board_create();
    BOARD_INST = sys.board;

#if CFG(SYSCOMM_ENABLED)
    syscomm_init(&sys.comm);
#endif

    main_proc.retval = __load_modules();

    if (main_proc.retval == CODE_SUCCESS) {
        for (int i = 0; i < __loaded_mod_count; i++) {
            module_start(sys.modules[i]);
        }
    }

    sys.state = OS_STATE_RUNNING;

#if !CFG(SYSTICK_ENABLED)
    while (sys.state < OS_STATE_STOPPING) {
        __os_update();

#if CFG_SYS_UPDATE_INTERVAL_MS
        sleep_ms(CFG_SYS_UPDATE_INTERVAL_MS);
#endif
    }
#endif

    return main_proc.retval;
}



//======== ERROR HANDLING ========//
__attribute__((weak)) code_t handle_code(code_t code) {
    if (code != CODE_SUCCESS) {
        // TODO: fatal error handling, break into debugger/loop, analyze stack and registers, etc.
        error(code, "received non-success code: %i", code);
        raise_error_msgf("receive non-success code: %i", code);
    }
    return code;
}

static int __catch(jmp_buf jmp) {
    code_t r = setjmp(jmp);

    if (r != CODE_SUCCESS) {
#if ALLOW_EXCEPTIONS
        fatal(r, "fatal exception caught: code=%i, process allowed to continue", r);
        return r;
#else
        ticks_t start = get_ticks();
        ticks_t now = start + 1001;
        while (1) {
            if (now - start > 1000) {
                fatal(r, "fatal exception caught: code=%i, process will not continue", r);
                start = now;
            }
            nop();
            now = get_ticks();
        }
#endif
    } else {
        return r;
    }
}

__attribute__((weak)) bool try(code_t code) {
    return try_catch(&__catch, code);
}

__attribute__((weak)) bool try_catch(ex_handler_t catch, code_t code) {
    if (catch(ex_main) == 0) {
        if (code < CODE_SUCCESS) {
            // TODO: fatal error handling, break into debugger/loop, analyze stack and registers, etc.
            // error(code, "received non-success code: %i", code);
            longjmp(ex_main, code);
            return false;
        } else if (code > CODE_SUCCESS) {
            info("received non-failure code: %i", code);
        }
        return true;
    } else {
        return false;
    }
}



//======== TIMED_FUNCS ========//
static idgen_t __timed_func_idgen = IDGEN_INIT;

typedef struct __timed_func {
    id32_t id;
    void (*func)(void *state);
    union {
        // TODO: can we merge frame_func and timed_func? the answer is yes.
        ticks_t target_ticks;
        frame_t target_frame;
    };
    ticks_t repeat;
    void *state;
    struct __timed_func *next;
} timed_func_t;

static timed_func_t *__timed_funcs = NULL;
static timed_func_t *__exec_func = NULL;

static void __place_timed_func(timed_func_t *func) {
    timed_func_t *tf = __timed_funcs;
    timed_func_t *prev = NULL;

    while (tf != NULL) {
        if (tf->target_ticks > func->target_ticks) {
            break;
        } else {
            prev = tf;
            tf = tf->next;
        }
    }

    if (prev == NULL) {
        __timed_funcs = func;
    } else {
        func->next = tf;
        prev->next = func;
    }
}

static bool __remove_timed_func(timed_func_t *func) {
    timed_func_t *tf = __timed_funcs;
    timed_func_t *prev = NULL;

    while (tf != NULL) {
        if (tf->id == func->id) {
            if (prev == NULL) {
                __timed_funcs = tf->next;
            } else {
                prev->next = tf->next;
            }
            return true;
        } else {
            prev = tf;
            tf = tf->next;
        }
    }

    return false;
}

len_t os_clear_timed_funcs() {
    timed_func_t *func = __timed_funcs;
    timed_func_t *next = NULL;
    len_t count = 0;

    while(func != NULL) {
        next = func->next;
        tfree(func);
        func = next;
        count++;
    }
    return count;
}

id32_t os_reg_timed_func(ticks_t target_ticks, ticks_t repeat, void (*func)(void *state), void *state) {
    timed_func_t *tf = talloc(sizeof(timed_func_t));
    tf->id = idgen_next(&__timed_func_idgen);
    tf->func = func;
    tf->target_ticks = sys.clk.ticks + target_ticks;
    tf->repeat = repeat;
    tf->state = state;
    tf->next = NULL;

    __place_timed_func(tf);

    return tf->id;
}

code_t os_stop_timed_func(id32_t func_id) {
    if (__exec_func != NULL && __exec_func->id == func_id) {
        // TODO: maybe we want to allow this? add a flagged_for_removal field or something?
        // especially for recurring funcs, seems like the place you would generally want to stop them
        // is from within the callback itself
        warn("cannot stop timed function %u while it is executing", func_id);
        return CODE_INVALID_STATE;
    }
    
    timed_func_t *tf = __timed_funcs;
    timed_func_t *prev = NULL;

    while (tf != NULL) {
        if (tf->id == func_id) {
            if (!__remove_timed_func(tf)) {
                warn("timed function with id %u not removed", tf->id);
            }

            tfree(tf);
            return CODE_SUCCESS;
        } else {
            prev = tf;
            tf = tf->next;
        }
    }

    return error(CODE_INVALID_ID, "timed function with id %u not found", func_id);
}

static void __exec_timed_funcs(frame_t frame) {
    timed_func_t *tf = __timed_funcs;
    timed_func_t *prev = NULL;

    while (tf != NULL) {
        if (tf->target_ticks <= sys.clk.ticks) {
            debug("executing timed_func %u", tf->id);
            __exec_func = tf;
            tf = __exec_func->next;
            __exec_func->func(__exec_func->state);

            if (__exec_func->repeat > 0) {
                __exec_func->target_ticks += __exec_func->repeat;

                __remove_timed_func(__exec_func);
                __place_timed_func(__exec_func);
            } else {
                __remove_timed_func(__exec_func);

                tfree(__exec_func);
            }

            __exec_func = NULL;
        } else {
            prev = tf;
            tf = tf->next;
        }
    }
}



//======== FRAME_FUNCS ========//
typedef struct __frame_func {
    void (*func)(void *state);
    frame_t target_frame;
    void *state;
    struct __frame_func *next;
} frame_func_t;

static frame_func_t *frame_funcs = NULL;

static void __exec_frame_funcs(frame_t frame) {
    frame_func_t *ff = frame_funcs;
    frame_func_t *prev = NULL;

    while (ff != NULL) {
        if (ff->target_frame <= frame) {
            debug("executing frame_func on frame=%llu, target=%llu", frame, ff->target_frame);
            ff->func(ff->state);

            if (prev == NULL) {
                frame_funcs = ff->next;
            } else {
                prev->next = ff->next;
            }

            tfree(ff);
            ff = prev == NULL ? frame_funcs : prev->next;
        } else {
            prev = ff;
            ff = ff->next;
        }
    }
}

code_t os_reg_frame_func(void (*func)(void *state), frame_t target_frame, void *state) {
    if (target_frame < sys.clk.cur_frame) {
        return error(CODE_INVALID_PARAM, "frame function registration failed: target frame %llu is in the past", target_frame);
    } else if (target_frame == sys.clk.cur_frame) {
        func(state);
        return CODE_SUCCESS;
    } else {
        frame_func_t *new_ff = talloc(sizeof(frame_func_t));
        new_ff->func = func;
        new_ff->target_frame = target_frame;
        new_ff->state = state;
        new_ff->next = NULL;

        // ff is the func we should insert directly after. if null, we set the top level func
        frame_func_t *ff = frame_funcs;
        while (ff != NULL) {
            if (ff->target_frame == target_frame) {
                frame_func_t *cur_frame_func = ff;
                while (cur_frame_func->next != NULL && cur_frame_func->next->target_frame == target_frame) {
                    cur_frame_func = cur_frame_func->next;
                }
                ff = cur_frame_func;
                break;
            } else if (ff->next == NULL || ff->next->target_frame > target_frame) {
                break;
            } else {
                ff = ff->next;
            }
        }

        debug("registered new frame func for target frame %llu", target_frame);
        
        if (ff == NULL) {
            frame_funcs = new_ff;
        } else {
            new_ff->next = ff->next;
            ff->next = new_ff;
        }

        return CODE_SUCCESS;
    }
}

