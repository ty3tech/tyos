#include "t3/modules/tsh/fs.h"


// cd [DIR]     change the working directory of the session, to / without DIR

static code_t __fs_cd_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_cd_t *self = (fs_cmd_cd_t *)impl;
    self->cmd = cmd;

    cli_cmd_get_str_opt(cmd, "dir", NULL, &self->path, "/");
    return CODE_SUCCESS;
}

static code_t __fs_cd_cmd_invoke(impl_t impl) {
    fs_cmd_cd_t *self = (fs_cmd_cd_t *)impl;
    tsh_session_t *session = tsh_session_of(self->cmd);

    fs_t *fs = NULL;
    char path[TSH_PATH_MAX + 1];
    try_fail(fs_cmd_resolve(self->cmd, self->path, &fs, path));

    // the working directory is only a path in the session. it is checked here, once,
    // and not held open.
    fs_dir_entry_t entry;
    code_t result = fs_stat_path(fs, path, &entry);
    if (FAILURE) {
        return fs_cmd_fail_path(self->cmd, result, NULL, self->path);
    }
    if (!has_flags(entry.attrs, FS_ATTR_DIRECTORY)) {
        return fs_cmd_fail_path(self->cmd, CODE_INVALID_TYPE, NULL, self->path);
    }

    try_fail(tsh_session_set_cwd(session, path));
    tsh_session_update_prompt(session, true);
    return CODE_SUCCESS;
}

const cli_cmd_info_t fs_cd_cmd_info = {
    .name = "cd",
    .description = "Change the working directory",
    .usage = "cd [DIR]",
    .help = "Makes DIR the directory that relative paths start from. Without DIR it goes back to /. '..' is the directory above, '.' the current one.",
    .impl_size = sizeof(fs_cmd_cd_t),
    .arg_count = 1,
    .args = {
        CLI_ARG2("dir", false, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, .datatype = DATATYPE_STRING, .description = "Directory to change to"),
    },
    .parse_cmd = __fs_cd_cmd_parse,
    .invoke_cmd = __fs_cd_cmd_invoke,
};
