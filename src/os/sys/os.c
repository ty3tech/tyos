#include "t3/core.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/io/irq.h"

sys_t sys;
proc_t main_proc;
jmp_t ex_main;

static void __on_log_write(void *sender, void *args) {
    log_writer_t *log = (log_writer_t *)args;
    if (log->log_counter == 0) {
        debug("[++++++++++++++++++ BEGIN FRAME %u ++++++++++++++++++]", sys.clk.cur_frame);
        indent(1);
    }
}

code_t __load_modules() {
    debug("loading core module");
    module_t *module = module_load();

    if (module == NULL) {
        raise_error_msg("failed to load core module");
        sys.modules = NULL;
        return -1;
    } 

    // TODO: support for multiple modules?
    sys.modules = module;
    module_init(module, &sys);

    stream_t *comm_send, *comm_receive;
    code_t code = module_get_comm_streams(module, &comm_send, &comm_receive);

    if (code != CODE_SUCCESS) {
        // this should fail eventually when all modules have comm
        warn("failed to get comm streams from module with code: %i", code);
    } else {
        syscomm_add_module(&sys.comm, module, comm_send, comm_receive);
    }

    return CODE_SUCCESS;
}

code_t sys_init(proc_handler_t main_init, proc_handler_t main_update, proc_handler_t main_exit) {
    // debug("initializing system");
    code_t result = CODE_SUCCESS;

    sys.id = SYSENV;

    main_proc.id = MAIN_PROC_ID;
    main_proc.impl = NULL;
    main_proc.proc_init = main_init;
    main_proc.proc_update = main_update;
    main_proc.state = PROC_STATE_INIT;
    main_proc.retval = CODE_SUCCESS;

    sys.state = OS_STATE_STARTING;

#ifdef T3_MOD_CORE_LOG
    log_init(true, &sys.clk, NULL);
    event_subscribe(&def_log.on_before_write, &__on_log_write);
#endif
    hal_time_init();
    hal_sys_init();

    stopwatch_init(&sys.clk, TIME_PREC_US, true);

    debug("initializing board");
    sys.board = board_create();

    syscomm_init(&sys.comm);

    main_proc.retval = __load_modules();

    if (main_proc.retval == CODE_SUCCESS) {
        main_proc.retval = main_proc.proc_init(&main_proc);
    }

    // if (try(__load_modules()) &&
    //     try(main_proc.proc_init(&main_proc))) {
        
    //     // code_t result;

    //     // while (sys.state < OS_STATE_STOPPING) {
    //     //     if (sys.state == OS_STATE_PAUSED) {
    //     //         nop();
    //     //     } else if (sys.state == OS_STATE_SLEEPING) {
    //     //         sleep_ticks(100);
    //     //     } else {
    //     //         result = main_update(&main_proc);
    //     //         // TODO: os update cycle...
    //     //     }
    //     // }
    // }

    // main_proc.retval = result;
    
    
    return main_proc.retval;
}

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

            tfree(ff, sizeof(frame_func_t));
            ff = prev == NULL ? frame_funcs : prev->next;
        } else {
            prev = ff;
            ff = ff->next;
        }
    }
}

#define OS_LONG_FRAME_TICKS 100000

void os_begin_frame() {
    indent_to(0);
    stopwatch_update(&sys.clk);

    // debug("[++++++++++++++++++ BEGIN FRAME %u ++++++++++++++++++]", sys.clk.cur_frame);
    // indent(1);

    if (sys.clk.elapsed_ticks > OS_LONG_FRAME_TICKS) {
        warn("frame %llu took %llu ticks to complete", sys.clk.cur_frame, sys.clk.elapsed_ticks);
    }

    __exec_frame_funcs(sys.clk.cur_frame);

    // syscomm_update(&sys.comm);
}

void os_end_frame() {
    if (def_log.log_counter > 0) {
        indent(-1);
        debug("[------------------ END FRAME %u ------------------]\r\n", sys.clk.cur_frame);

        def_log.log_counter = 0;
    }
}

__attribute__((weak)) code_t handle_code(code_t code) {
    if (code != CODE_SUCCESS) {
        // TODO: fatal error handling, break into debugger/loop, analyze stack and registers, etc.
        error(code, "received non-success code: %i", code);
        raise_error_msgf("receive non-success code: %i", code);
    }
    return code;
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