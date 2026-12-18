#pragma once


#include "t3_common.h"
#include "t3/cli.h"
#include "t3/core/log.h"
#include "t3/cli.h"
#include "t3/core/stream.h"
#include "t3/core/events.h"
#include "t3/core/mem.h"
#include "t3/io/storage.h"
#include "t3/io/fs.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/core/pipe.h"


// longest path a session works with, without the terminator
#define TSH_PATH_MAX 255
#define TSH_PROMPT_MAX 48
// bytes that can be typed ahead of a program in the foreground
#define TSH_FG_INPUT_SIZE 64

/*
 * A session is one conversation with tsh: one cli (a terminal on some stream) and the
 * state that belongs to whoever is typing there. See the README of the module.
 *
 * Commands are stateless. Everything that has to survive from one command to the next
 * lives here, and a command reaches it with tsh_session_of(cmd), never through a global.
 * There is one session today (sh_local). With that rule a second one (another UART, usb,
 * a network connection) gets its own working directory without touching the commands.
 */
typedef struct {
    cli_t cli;
    ticks_t session_start;
    ticks_t last_received;
    // named values of the session
    hashtable_t state;
    // current working directory: absolute, normalized, "/" or "/a/b" (no slash at the end)
    char cwd[TSH_PATH_MAX + 1];
    // what cli.prompt points to, see tsh_session_update_prompt
    char prompt[TSH_PROMPT_MAX];
    // exit code of the last module started from this session that has ended
    code_t last_exit_code;
    // The module in the foreground, or NULL. While there is one it has the terminal: what
    // is typed goes into fg_in, which is its `in` stream, and Ctrl-C asks it to end.
    struct __module *fg_module;
    pipe_stream_t fg_in;
    byte_t fg_in_buf[TSH_FG_INPUT_SIZE];
} tsh_session_t;


extern tsh_session_t sh_local;

void tsh_session_init(tsh_session_t *self);
/**
 * The session a command was typed in.
 */
tsh_session_t *tsh_session_of(cli_cmd_t *cmd);
/**
 * Turn a path as typed into an absolute, normalized one: relative paths start at the
 * working directory of the session, "." and ".." are resolved, repeated and trailing
 * slashes are dropped. ".." at the root stays at the root. Nothing is looked up, the
 * path does not have to exist.
 *
 * @out: at least TSH_PATH_MAX + 1 bytes
 * @return CODE_INVALID_PATH if the result is longer than TSH_PATH_MAX
 */
code_t tsh_resolve_path(tsh_session_t *self, const char *path, char *out);
/**
 * Set the working directory. @path is resolved first. Whether it is a directory is the
 * business of the caller (cd checks it).
 */
code_t tsh_session_set_cwd(tsh_session_t *self, const char *path);
/**
 * Rebuild the prompt: the working directory while a file system is mounted, then
 * TSH_CLI_PROMPT. Called by the commands that change either.
 */
void tsh_session_update_prompt(tsh_session_t *self, bool fs_mounted);