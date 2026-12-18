#include "t3/modules/tsh/sys.h"


// Jobs: what a command line starts, see tsh_job_t in core.h and the README.
//
//   hello 5                  a module by its name, with arguments, in the foreground
//   hello &                  in the background
//   hello | shout | count    joined with pipes
//   ls | shout               the first part may be a command of the shell
//
// A part of a line writes to its `out` stream and reads from its `in` stream. The shell
// decides what those are: the terminal, or a pipe to the next part. When a part ends,
// the pipe it wrote to is closed, so the next part reads the rest and then sees the end
// of its input. The pipe it read from is closed for writing, so the part before it finds
// out that nobody listens.

static void __on_interrupt(event_args_t *eargs);

static stream_t *__terminal(tsh_session_t *session) {
    return session->cli.writer != NULL ? session->cli.writer->stream : NULL;
}

// every stage has ended
static void __job_finish(tsh_session_t *session) {
    tsh_job_t *job = &session->job;
    job->active = false;
    session->last_exit_code = job->exit_code;

    if (!job->foreground) {
        cli_notify(&session->cli, "[done: %s]", code_to_string(job->exit_code));
        return;
    }

    // nobody reads what is typed any more
    stream_close(&job->in.stream);
    if (session->cli.reader != NULL) {
        event_unsubscribe(&session->cli.reader->on_interrupt, __on_interrupt);
    }
    // like a shell: silence when all went well
    if (job->exit_code != CODE_SUCCESS && job->stage_count > 0) {
        tsh_stage_t *last = &job->stages[job->stage_count - 1];
        if (last->module != NULL && last->module->proc != NULL) {
            cli_println(&session->cli, "%s: exited with %s", last->module->proc->name, code_to_string(job->exit_code));
        }
    }
    if (session->cli.reader != NULL) {
        cli_reader_release_input(session->cli.reader);
    }
}

// a stage of the job has ended
static void __on_stage_exit(event_args_t *eargs) {
    proc_t *proc = (proc_t *)eargs->sender;
    tsh_stage_t *stage = (tsh_stage_t *)eargs->state;
    if (proc == NULL || stage == NULL || stage->session == NULL || !stage->running) {
        return;
    }
    tsh_session_t *session = stage->session;
    tsh_job_t *job = &session->job;

    stage->running = false;
    if (job->running > 0) {
        job->running--;
    }

    // the next part gets the rest and then the end of its input
    if (stage->index + 1 < job->stage_count) {
        stream_close(&job->pipes[stage->index].stream);
    } else {
        job->exit_code = proc->retval;
    }
    // the part before it writes to nobody now
    if (stage->index > 0) {
        pipe_stream_close_read(&job->pipes[stage->index - 1]);
    }

    if (job->running == 0) {
        __job_finish(session);
    }
}

// a single module in the background has ended
static void __on_background_exit(event_args_t *eargs) {
    proc_t *proc = (proc_t *)eargs->sender;
    tsh_session_t *session = (tsh_session_t *)eargs->state;
    if (proc == NULL || session == NULL) {
        return;
    }
    session->last_exit_code = proc->retval;
    cli_notify(&session->cli, "[%s exited: %s]", proc->name, code_to_string(proc->retval));
}

// Ctrl-C while a job is in the foreground: every part that still runs is asked to end.
// asked, not cut off: their stop and dispose handlers run.
static void __on_interrupt(event_args_t *eargs) {
    tsh_session_t *session = (tsh_session_t *)eargs->state;
    if (session == NULL || !session->job.active) {
        return;
    }
    for (int i = 0; i < session->job.stage_count; i++) {
        tsh_stage_t *stage = &session->job.stages[i];
        if (stage->running && stage->module != NULL) {
            try(module_exit(stage->module, CODE_DISPOSED));
        }
    }
}

// one part of a line
typedef struct {
    char **argv;
    int argc;
    module_t *module;
    // a command of the shell, not a module
    bool builtin;
} job_part_t;

static code_t __fail(tsh_session_t *session, code_t code, const char *format, ...) {
    char msg[160];
    va_list valist;
    va_start(valist, format);
    vsnprintf(msg, sizeof(msg), format, valist);
    va_end(valist);
    cli_println(&session->cli, "%s", msg);
    return error(code, "tsh: %s", msg);
}

code_t tsh_job_start(tsh_session_t *session, char **words, int word_count, bool modules_only) {
    validate_not_null(session, words);
    if (word_count <= 0) {
        return CODE_UNHANDLED;
    }

    // & at the end: in the background
    bool background = false;
    if (strcmp(words[word_count - 1], "&") == 0) {
        background = true;
        word_count--;
        if (word_count == 0) {
            return __fail(session, CODE_INVALID_PARAM, "tsh: nothing to run before &");
        }
    }

    // split at |
    job_part_t parts[TSH_JOB_STAGES_MAX];
    int part_count = 0;
    int start = 0;
    for (int i = 0; i <= word_count; i++) {
        if (i < word_count && strcmp(words[i], "|") != 0) {
            continue;
        }
        if (i == start) {
            return __fail(session, CODE_INVALID_PARAM, "tsh: nothing to run %s |", i == 0 ? "before" : "after");
        }
        if (part_count >= TSH_JOB_STAGES_MAX) {
            return __fail(session, CODE_INVALID_PARAM, "tsh: a line can have %d parts joined with | at most", TSH_JOB_STAGES_MAX);
        }
        parts[part_count].argv = &words[start];
        parts[part_count].argc = i - start;
        parts[part_count].module = NULL;
        parts[part_count].builtin = false;
        part_count++;
        start = i + 1;
    }

    // what is each part? commands of the shell come first, then the modules. (a search
    // path for programs on storage comes here later.)
    for (int i = 0; i < part_count; i++) {
        const char *name = parts[i].argv[0];
        bool is_cmd = !(modules_only && i == 0) && cli_cmd_find(name) != NULL;
        if (is_cmd) {
            parts[i].builtin = true;
        } else {
            parts[i].module = module_find(name);
        }

        if (part_count == 1 && (is_cmd || parts[i].module == NULL)) {
            if (background && is_cmd) {
                return __fail(session, CODE_INVALID_PARAM, "tsh: %s is a command of the shell, it can't run in the background", name);
            }
            // one plain command, or nothing known: the cli deals with it
            return CODE_UNHANDLED;
        }
        if (is_cmd && i > 0) {
            return __fail(session, CODE_INVALID_PARAM, "tsh: %s is a command of the shell, it can only be the first part of a pipe", name);
        }
        if (!is_cmd && parts[i].module == NULL) {
            return __fail(session, CODE_NOT_FOUND, "%s: command not found. Type 'help' for the commands and 'lsmod' for the modules.", name);
        }
        if (parts[i].module != NULL) {
            if (module_is_loaded(parts[i].module)) {
                return __fail(session, CODE_INVALID_STATE, "%s: is already running", name);
            }
            for (int k = 0; k < i; k++) {
                if (parts[k].module == parts[i].module) {
                    return __fail(session, CODE_INVALID_STATE, "%s: can't run twice at the same time yet", name);
                }
            }
        }
    }

    stream_t *terminal = __terminal(session);

    // a single module in the background: no pipes, no input, nothing to keep track of
    if (part_count == 1 && (background || session->cli.reader == NULL)) {
        module_launch_t opts = { .argc = parts[0].argc, .argv = parts[0].argv, .in = NULL, .out = terminal, .err = terminal };
        code_t result = module_launch(parts[0].module, &opts);
        if (FAILURE) {
            return __fail(session, result, "%s: failed to start (%s). See the log for details.", parts[0].argv[0], code_to_string(result));
        }
        // a proc gets the input of the one that starts it. in the background it has none.
        parts[0].module->proc->in = NULL;
        try(event_subscribe(&parts[0].module->proc->on_exit, __on_background_exit, session));
        return CODE_SUCCESS;
    }

    tsh_job_t *job = &session->job;
    if (job->active) {
        return __fail(session, CODE_INVALID_STATE, "tsh: the job that was started before is still running");
    }

    job->active = true;
    job->foreground = !background;
    job->stage_count = part_count;
    job->running = 0;
    job->exit_code = CODE_SUCCESS;
    pipe_stream_reset(&job->in);
    for (int i = 0; i < TSH_JOB_STAGES_MAX - 1; i++) {
        pipe_stream_reset(&job->pipes[i]);
    }

    // the modules. they start on the next frame, so the order here does not matter.
    for (int i = 0; i < part_count; i++) {
        tsh_stage_t *stage = &job->stages[i];
        stage->session = session;
        stage->index = i;
        stage->module = parts[i].module;
        stage->running = false;
        if (parts[i].builtin) {
            continue;
        }

        module_launch_t opts = {
            .argc = parts[i].argc,
            .argv = parts[i].argv,
            .in = i > 0 ? &job->pipes[i - 1].stream : (job->foreground ? &job->in.stream : NULL),
            .out = i + 1 < part_count ? &job->pipes[i].stream : terminal,
            .err = terminal,
        };
        code_t result = module_launch(stage->module, &opts);
        if (FAILURE) {
            // take down what was started already
            for (int k = 0; k < i; k++) {
                if (job->stages[k].running) {
                    event_unsubscribe(&job->stages[k].module->proc->on_exit, __on_stage_exit);
                    job->stages[k].running = false;
                    try(module_exit(job->stages[k].module, CODE_DISPOSED));
                }
            }
            job->active = false;
            return __fail(session, result, "%s: failed to start (%s). See the log for details.", parts[i].argv[0], code_to_string(result));
        }
        if (opts.in == NULL) {
            stage->module->proc->in = NULL;
        }
        stage->running = true;
        job->running++;
        try(event_subscribe(&stage->module->proc->on_exit, __on_stage_exit, stage));
    }

    if (job->foreground) {
        try(event_subscribe(&session->cli.reader->on_interrupt, __on_interrupt, session));
        try(cli_reader_redirect_input(session->cli.reader, &job->in.stream));
    }

    // a command of the shell as the first part runs to its end right here, with the pipe
    // in the place of the terminal. the part after it has not started yet, so everything
    // the command writes has to fit in the pipe.
    if (parts[0].builtin) {
        cli_msg_t sub = { .name = parts[0].argv[0], .args = &parts[0].argv[1], .arg_count = parts[0].argc - 1 };
        cli_writer_t *writer = session->cli.writer;
        stream_t *saved = writer->stream;
        writer->stream = &job->pipes[0].stream;
        try(cli_exec_msg(&session->cli, &sub));
        writer->stream = saved;

        if (job->pipes[0].refused > 0) {
            cli_println(&session->cli, "tsh: the output of %s did not fit in the pipe, %u bytes are missing", parts[0].argv[0], (unsigned int)job->pipes[0].refused);
        }
        stream_close(&job->pipes[0].stream);
    }

    return CODE_SUCCESS;
}

code_t tsh_dispatch(cli_t *cli, cli_msg_t *msg) {
    if (cli == NULL || msg == NULL || msg->name == NULL) {
        return CODE_UNHANDLED;
    }
    // the cli of a tsh session is always the one inside the session
    tsh_session_t *session = (tsh_session_t *)((char *)cli - offsetof(tsh_session_t, cli));

    // the line as its words
    int word_count = 1 + (int)msg->arg_count;
    char *words[word_count];
    words[0] = msg->name;
    for (int i = 0; i < (int)msg->arg_count; i++) {
        words[i + 1] = msg->args[i];
    }

    return tsh_job_start(session, words, word_count, false);
}
