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
// parts of one line joined with |
#define TSH_JOB_STAGES_MAX 4
// bytes that can wait between two parts of a pipe
#define TSH_PIPE_SIZE 512

struct __tsh_session;

// one part of a job: a module running as a process
typedef struct {
    struct __tsh_session *session;
    struct __module *module;
    uint8_t index;
    bool running;
} tsh_stage_t;

/*
 * A job: what one command line started, one module or several joined with pipes. A
 * session has room for one job that is in the foreground or has pipes. A single module in
 * the background needs none of this and does not use the slot. See sys/job.c.
 */
typedef struct {
    bool active;
    bool foreground;
    tsh_stage_t stages[TSH_JOB_STAGES_MAX];
    uint8_t stage_count;
    // stages that have not ended yet
    uint8_t running;
    // of the last stage
    code_t exit_code;
    // what is typed while the job is in the foreground: the input of its first stage
    pipe_stream_t in;
    // pipes[i] is between stage i and stage i + 1
    pipe_stream_t pipes[TSH_JOB_STAGES_MAX - 1];
} tsh_job_t;

/*
 * A session is one conversation with tsh: one cli (a terminal on some stream) and the
 * state that belongs to whoever is typing there. See the README of the module.
 *
 * Commands are stateless. Everything that has to survive from one command to the next
 * lives here, and a command reaches it with tsh_session_of(cmd), never through a global.
 * There is one session today (sh_local). With that rule a second one (another UART, usb,
 * a network connection) gets its own working directory without touching the commands.
 */
typedef struct __tsh_session {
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
    tsh_job_t job;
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