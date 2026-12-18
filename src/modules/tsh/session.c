#include "t3/modules/tsh/module.h"


// The session: what tsh remembers between commands. See core.h and the README.

void tsh_session_init(tsh_session_t *self) {
    strcpy(self->cwd, "/");
    self->last_exit_code = CODE_SUCCESS;
    self->job.active = false;
    self->job.stage_count = 0;
    self->job.running = 0;
    pipe_stream_init(&self->job.in, NULL, TSH_FG_INPUT_SIZE);
    for (int i = 0; i < TSH_JOB_STAGES_MAX - 1; i++) {
        pipe_stream_init(&self->job.pipes[i], NULL, TSH_PIPE_SIZE);
    }
    self->session_start = get_ticks();
    self->last_received = 0;
    tsh_session_update_prompt(self, false);
}

tsh_session_t *tsh_session_of(cli_cmd_t *cmd) {
    if (cmd == NULL || cmd->cli == NULL) {
        return &sh_local;
    }
    // the cli of a tsh command is always the one inside a session
    return (tsh_session_t *)((char *)cmd->cli - offsetof(tsh_session_t, cli));
}

code_t tsh_resolve_path(tsh_session_t *self, const char *path, char *out) {
    validate_not_null(self, path, out);

    // start from the working directory unless the path is absolute. out_len is the
    // length of what is in out, without a slash at the end ("" stands for the root).
    len_t out_len = 0;
    if (path[0] != '/') {
        out_len = strnlen(self->cwd, TSH_PATH_MAX);
        memcpy(out, self->cwd, out_len);
        if (out_len == 1) {
            // "/"
            out_len = 0;
        }
    }

    const char *p = path;
    while (*p != '\0') {
        while (*p == '/') {
            p++;
        }
        const char *part = p;
        while (*p != '\0' && *p != '/') {
            p++;
        }
        len_t part_len = p - part;

        if (part_len == 0 || (part_len == 1 && part[0] == '.')) {
            continue;
        }
        if (part_len == 2 && part[0] == '.' && part[1] == '.') {
            // up one directory: cut the last part
            while (out_len > 0 && out[out_len - 1] != '/') {
                out_len--;
            }
            if (out_len > 0) {
                out_len--;
            }
            continue;
        }
        if (out_len + 1 + part_len > TSH_PATH_MAX) {
            return CODE_INVALID_PATH;
        }
        out[out_len++] = '/';
        memcpy(out + out_len, part, part_len);
        out_len += part_len;
    }

    if (out_len == 0) {
        out[out_len++] = '/';
    }
    out[out_len] = '\0';
    return CODE_SUCCESS;
}

code_t tsh_session_set_cwd(tsh_session_t *self, const char *path) {
    char resolved[TSH_PATH_MAX + 1];
    code_t result = tsh_resolve_path(self, path, resolved);
    if (FAILURE) {
        return result;
    }
    strcpy(self->cwd, resolved);
    return CODE_SUCCESS;
}

void tsh_session_update_prompt(tsh_session_t *self, bool fs_mounted) {
    const char *suffix = TSH_CLI_PROMPT;
    if (suffix == NULL) {
        self->cli.prompt = NULL;
        return;
    }

    if (!fs_mounted) {
        snprintf(self->prompt, TSH_PROMPT_MAX, "%s", suffix);
    } else {
        // a long path shows its end
        len_t room = TSH_PROMPT_MAX - 1 - strlen(suffix);
        len_t cwd_len = strlen(self->cwd);
        if (cwd_len <= room) {
            snprintf(self->prompt, TSH_PROMPT_MAX, "%s%s", self->cwd, suffix);
        } else {
            snprintf(self->prompt, TSH_PROMPT_MAX, "...%s%s", self->cwd + cwd_len - (room - 3), suffix);
        }
    }
    self->cli.prompt = self->prompt;
}
