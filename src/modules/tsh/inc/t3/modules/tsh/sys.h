#pragma once


#include "t3/modules/tsh/core.h"
#include "t3/sys/modules.h"


// run and kill
typedef struct {
    cli_cmd_t *cmd;
    char *name;
    // `run NAME &`
    bool background;
} sys_cmd_run_t;

typedef struct {
    cli_cmd_t *cmd;
} sys_cmd_lsmod_t;


/**
 * Start what a line asks for: `NAME ARGS... [| NAME ARGS...]... [&]`, given as its words.
 * A part is a module of the firmware. The first part of a pipe may also be a command of
 * the shell. Tells the user on the cli when it can't be started.
 *
 * @modules_only: the first word names a module even if a command has the same name
 * @return CODE_UNHANDLED (nothing was written) if the line is one plain command or names
 *         nothing that is known: the caller lets the cli deal with it
 */
code_t tsh_job_start(tsh_session_t *session, char **words, int word_count, bool modules_only);
/**
 * The `dispatch` hook of the cli of a session: gets every line before the commands do.
 */
code_t tsh_dispatch(cli_t *cli, cli_msg_t *msg);

extern const cli_cmd_info_t sys_run_cmd_info;
extern const cli_cmd_info_t sys_kill_cmd_info;
extern const cli_cmd_info_t sys_lsmod_cmd_info;
extern const cli_cmd_info_t sys_free_cmd_info;
