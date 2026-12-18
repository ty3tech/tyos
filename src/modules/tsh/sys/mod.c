#include "t3/modules/tsh/sys.h"


// lsmod            list the modules of this firmware and whether they run
// run NAME [&]     start a module, also when a command of the shell has the same name
// kill NAME        end a running module
//
// A module is the program, see docs/runtime-modules.md. A module is usually started by
// typing its name, with arguments and pipes: that is in job.c. `run` is the same thing
// for one module without arguments.

static const char *__state_name(module_t *module) {
    switch (module->state) {
        case MOD_STATE_UNLOADED: return "stopped";
        case MOD_STATE_INITIALIZED: return "starting";
        case MOD_STATE_DISABLED: return "disabled";
        case MOD_STATE_IDLE:
        case MOD_STATE_RUNNING: return "running";
        case MOD_STATE_PAUSED: return "paused";
        case MOD_STATE_HALTED: return "stopping";
        case MOD_STATE_ERROR: return "failed";
        default: return "?";
    }
}

static code_t __find_module(cli_cmd_t *cmd, const char *name, module_t **out_module) {
    *out_module = module_find(name);
    if (*out_module == NULL) {
        return cli_cmd_fail(cmd, CODE_NOT_FOUND, "%s: no such module. See lsmod for the modules of this firmware.", name);
    }
    return CODE_SUCCESS;
}

static code_t __sys_name_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    sys_cmd_run_t *self = (sys_cmd_run_t *)impl;
    self->cmd = cmd;
    self->background = false;
    try_fail(cli_cmd_get_str_req(cmd, "name", NULL, &self->name));

    if (strcmp(cmd->info->name, "run") == 0) {
        char *amp = NULL;
        cli_cmd_get_str_opt(cmd, "background", NULL, &amp, NULL);
        if (amp != NULL) {
            if (strcmp(amp, "&") != 0) {
                return cli_cmd_fail(cmd, CODE_INVALID_PARAM, "unexpected '%s' after the name. To give a module arguments, type its name without run: %s %s", amp, self->name, amp);
            }
            self->background = true;
        }
    }
    return CODE_SUCCESS;
}

static code_t __sys_run_cmd_invoke(impl_t impl) {
    sys_cmd_run_t *self = (sys_cmd_run_t *)impl;
    tsh_session_t *session = tsh_session_of(self->cmd);

    module_t *module = NULL;
    try_fail(__find_module(self->cmd, self->name, &module));

    char *words[2] = { self->name, "&" };
    code_t result = tsh_job_start(session, words, self->background ? 2 : 1, true);
    if (FAILURE) {
        // tsh_job_start has told the user
        self->cmd->error_reported = true;
    }
    return result;
}

static code_t __sys_kill_cmd_invoke(impl_t impl) {
    sys_cmd_run_t *self = (sys_cmd_run_t *)impl;

    module_t *module = NULL;
    try_fail(__find_module(self->cmd, self->name, &module));

    if (!module_is_loaded(module)) {
        return cli_cmd_fail(self->cmd, CODE_INVALID_STATE, "%s: is not running", self->name);
    }
    if (module->proc == PROC_CURRENT) {
        // there would be nothing left to type the next command into
        return cli_cmd_fail(self->cmd, CODE_ACCESS_DENIED, "%s: is this shell, it can't end itself", self->name);
    }

    // the module gets to run its stop and dispose handlers, it is not cut off
    code_t result = module_exit(module, CODE_DISPOSED);
    if (FAILURE) {
        return cli_cmd_fail(self->cmd, result, "%s: failed to stop (%s). See the log for details.", self->name, code_to_string(result));
    }
    return CODE_SUCCESS;
}

static code_t __sys_lsmod_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    sys_cmd_lsmod_t *self = (sys_cmd_lsmod_t *)impl;
    self->cmd = cmd;
    return CODE_SUCCESS;
}

static code_t __sys_lsmod_cmd_invoke(impl_t impl) {
    sys_cmd_lsmod_t *self = (sys_cmd_lsmod_t *)impl;

    // MEM: bytes that are allocated now and were allocated while the module ran. after it
    // has ended: what was left over, apart from its own memory, which is freed.
    cli_cmd_println(self->cmd, "%-16s %-9s %-5s %-8s %s", "NAME", "STATE", "PROC", "MEM", "LAST EXIT");
    for (int i = 0; i < module_registered_count(); i++) {
        const module_reg_t *reg = module_get_reg(i);
        if (reg == NULL || reg->module == NULL) {
            continue;
        }
        module_t *module = reg->module;
        proc_t *proc = module->proc;

        char proc_id[12] = "-";
        if (proc != NULL && module_is_loaded(module)) {
            snprintf(proc_id, sizeof(proc_id), "%u", (unsigned int)proc->id);
        }
        // a proc that has run before keeps the code of its last run until the next one
        const char *last_exit = "-";
        if (proc != NULL && !module_is_loaded(module) && proc->status >= PROC_STATUS_STOPPED) {
            last_exit = code_to_string(proc->retval);
        }
        char mem_text[12] = "-";
        if (proc != NULL && module_is_loaded(module)) {
            mem_owner_stats_t stats;
            proc_mem_stats(proc, &stats);
            snprintf(mem_text, sizeof(mem_text), "%u", (unsigned int)stats.bytes);
        } else if (proc != NULL && proc->status >= PROC_STATUS_STOPPED) {
            snprintf(mem_text, sizeof(mem_text), "%u", (unsigned int)proc->left_bytes);
        }
        cli_cmd_println(self->cmd, "%-16s %-9s %-5s %-8s %s", module_get_name(reg), __state_name(module), proc_id, mem_text, last_exit);
    }
    return CODE_SUCCESS;
}

// free     how much memory is allocated
static code_t __sys_free_cmd_invoke(impl_t impl) {
    sys_cmd_lsmod_t *self = (sys_cmd_lsmod_t *)impl;

    len_t count = 0;
    size_t bytes = 0;
    mem_usage(&count, &bytes);
#if TRACK_ALLOCS
    cli_cmd_println(self->cmd, "%u bytes in %u allocations", (unsigned int)bytes, (unsigned int)count);
    mem_owner_stats_t stats;
    mem_owner_stats(NULL, &stats);
    cli_cmd_println(self->cmd, "%u bytes in %u allocations belong to no process", (unsigned int)stats.bytes, (unsigned int)stats.count);
    return CODE_SUCCESS;
#else
    return cli_cmd_fail(self->cmd, CODE_UNSUPPORTED, "allocations are not tracked in this build (TRACK_ALLOCS)");
#endif
}

const cli_cmd_info_t sys_free_cmd_info = {
    .name = "free",
    .description = "Show how much memory is allocated",
    .usage = "free",
    .help = "Shows the bytes and the number of allocations on the heap, and the part that belongs to no process. lsmod shows it for each module. This is what was asked for, without what the allocator needs for itself.",
    .impl_size = sizeof(sys_cmd_lsmod_t),
    .arg_count = 0,
    .parse_cmd = __sys_lsmod_cmd_parse,
    .invoke_cmd = __sys_free_cmd_invoke,
};

const cli_cmd_info_t sys_run_cmd_info = {
    .name = "run",
    .description = "Start a module",
    .usage = "run NAME [&]",
    .help = "Starts the module NAME of this firmware as a process. It has the terminal until it ends: what you type is its input, Ctrl-C asks it to end. With & it runs in the background: the prompt comes back at once and its end is reported when it happens. lsmod lists the modules. A module is also started by typing its name, then it can have arguments and be joined to others with |.",
    .impl_size = sizeof(sys_cmd_run_t),
    .arg_count = 2,
    .args = {
        CLI_ARG_POS("name", .datatype = DATATYPE_STRING, .description = "Module to start"),
        CLI_ARG2("background", false, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, .datatype = DATATYPE_STRING, .description = "& to run in the background"),
    },
    .parse_cmd = __sys_name_cmd_parse,
    .invoke_cmd = __sys_run_cmd_invoke,
};

const cli_cmd_info_t sys_kill_cmd_info = {
    .name = "kill",
    .description = "End a running module",
    .usage = "kill NAME",
    .help = "Asks the running module NAME to end. It gets to clean up first, so it ends a moment later.",
    .impl_size = sizeof(sys_cmd_run_t),
    .arg_count = 1,
    .args = {
        CLI_ARG_POS("name", .datatype = DATATYPE_STRING, .description = "Module to end"),
    },
    .parse_cmd = __sys_name_cmd_parse,
    .invoke_cmd = __sys_kill_cmd_invoke,
};

const cli_cmd_info_t sys_lsmod_cmd_info = {
    .name = "lsmod",
    .description = "List the modules and whether they run",
    .usage = "lsmod",
    .help = "Lists the modules of this firmware: name, state, the id of the process while it runs, memory, and the exit code of its last run. MEM is the bytes allocated while the module ran that are still allocated. For a module that has ended it is what was left behind, apart from its own memory, which is freed.",
    .impl_size = sizeof(sys_cmd_lsmod_t),
    .arg_count = 0,
    .parse_cmd = __sys_lsmod_cmd_parse,
    .invoke_cmd = __sys_lsmod_cmd_invoke,
};

static void __register_tsh_sys_cmds() {
    cli_cmd_register(&sys_run_cmd_info);
    cli_cmd_register(&sys_kill_cmd_info);
    cli_cmd_register(&sys_lsmod_cmd_info);
    cli_cmd_register(&sys_free_cmd_info);
}

STARTUP_TASK(__register_tsh_sys_cmds, PRIORITY_MIN, NULL);
