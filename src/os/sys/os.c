#include "t3/core.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/io/irq.h"

sys_t sys;
proc_t main_proc;
jmp_t ex_main;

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
        sys_comm_add_module(&sys.comm, module, comm_send, comm_receive);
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
#endif
    
    hal_time_init();
    hal_sys_init();

    stopwatch_init(&sys.clk, TIME_PREC_US, true);

    debug("initializing board");
    sys.board = board_create();

    sys_comm_init(&sys.comm);

    if (try(__load_modules()) &&
        try(main_proc.proc_init(&main_proc))) {
        
        if (sys.comm.recv->irq_rx != NULL) {
            sys.comm.use_irq_receive = try(irq_enable(sys.comm.recv->irq_rx));

            if (sys.comm.use_irq_receive) {
                debug("syscomm irq enabled");
            } else {
                debug("syscomm irq disabled");
            }
        }
        
        code_t result;

        while (sys.state < OS_STATE_STOPPING) {
            if (sys.state == OS_STATE_PAUSED) {
                nop();
            } else if (sys.state == OS_STATE_SLEEPING) {
                sleep_ticks(100);
            } else {
                result = main_update(&main_proc);
                // TODO: os update cycle...
            }
        }
    }

    main_proc.retval = result;
    
    return result;
}

void os_update() {
    time_base_t before = sys.clk.total_elapsed;
    stopwatch_update(&sys.clk);

    if (sys.clk.total_elapsed == before) {
        warn("sysclk did not update from %lf ticks!", before);
    }

    sys_comm_update(&sys.comm);
}

__attribute__((weak)) code_t handle_code(code_t code) {
    if (code != CODE_SUCCESS) {
        // TODO: fatal error handling, break into debugger/loop, analyze stack and registers, etc.
        error(code, "received non-success code: %i", code);
        raise_error_msgf("receive non-success code: %i", code);
    }
    return code;
}

static int __catch(jmp_buf jmp) {
    int r = setjmp(jmp);

    if (r != 0) {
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