#include "t3/modules/tsh/fs.h"


// rm FILE          remove a file
// rmdir DIR        remove an empty directory

static code_t __fs_rm_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_rm_t *self = (fs_cmd_rm_t *)impl;
    self->cmd = cmd;

    // the arg is called "file" for rm and "dir" for rmdir
    return cli_cmd_get_str_req(cmd, cmd->info->args[0].long_name, NULL, &self->path);
}

static code_t __remove(fs_cmd_rm_t *self, bool want_dir) {
    fs_t *fs = NULL;
    char path[TSH_PATH_MAX + 1];
    try_fail(fs_cmd_resolve(self->cmd, self->path, &fs, path));

    fs_dir_entry_t entry;
    code_t result = fs_stat_path(fs, path, &entry);
    if (FAILURE) {
        return fs_cmd_fail_path(self->cmd, result, "cannot remove", self->path);
    }

    bool is_dir = has_flags(entry.attrs, FS_ATTR_DIRECTORY);
    if (is_dir && !want_dir) {
        return cli_cmd_fail(self->cmd, CODE_INVALID_TARGET, "cannot remove '%s': Is a directory. Use rmdir.", self->path);
    } else if (!is_dir && want_dir) {
        return fs_cmd_fail_path(self->cmd, CODE_INVALID_TYPE, "failed to remove", self->path);
    }

    if (is_dir) {
        // the working directory, or one above it, must not vanish under the session
        const char *cwd = tsh_session_of(self->cmd)->cwd;
        len_t len = strlen(path);
        if (len == 1 || (strncmp(cwd, path, len) == 0 && (cwd[len] == '\0' || cwd[len] == '/'))) {
            return cli_cmd_fail(self->cmd, CODE_INVALID_OPERATION, "failed to remove '%s': it is the working directory or above it", self->path);
        }
    }

    result = fs_remove_path(fs, path);
    if (FAILURE) {
        return fs_cmd_fail_path(self->cmd, result, want_dir ? "failed to remove" : "cannot remove", self->path);
    }
    return CODE_SUCCESS;
}

static code_t __fs_rm_cmd_invoke(impl_t impl) {
    return __remove((fs_cmd_rm_t *)impl, false);
}

static code_t __fs_rmdir_cmd_invoke(impl_t impl) {
    return __remove((fs_cmd_rm_t *)impl, true);
}

const cli_cmd_info_t fs_rm_cmd_info = {
    .name = "rm",
    .description = "Remove a file",
    .usage = "rm FILE",
    .help = "Removes FILE. It does not ask, and there is no way to get the file back. Directories are removed with rmdir.",
    .impl_size = sizeof(fs_cmd_rm_t),
    .arg_count = 1,
    .args = {
        CLI_ARG_POS("file", .datatype = DATATYPE_STRING, .description = "File to remove"),
    },
    .parse_cmd = __fs_rm_cmd_parse,
    .invoke_cmd = __fs_rm_cmd_invoke,
};

const cli_cmd_info_t fs_rmdir_cmd_info = {
    .name = "rmdir",
    .description = "Remove an empty directory",
    .usage = "rmdir DIR",
    .help = "Removes the directory DIR, which must be empty.",
    .impl_size = sizeof(fs_cmd_rm_t),
    .arg_count = 1,
    .args = {
        CLI_ARG_POS("dir", .datatype = DATATYPE_STRING, .description = "Directory to remove"),
    },
    .parse_cmd = __fs_rm_cmd_parse,
    .invoke_cmd = __fs_rmdir_cmd_invoke,
};
