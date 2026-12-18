#include "t3/modules/tsh/fs.h"


// ls [-l] [-a] [PATH]      list a directory (the working directory without PATH)

static void __print_entry(fs_cmd_ls_t *self, fs_dir_entry_t *entry) {
    bool is_dir = has_flags(entry->attrs, FS_ATTR_DIRECTORY);
    if (self->long_format) {
        if (is_dir) {
            cli_cmd_println(self->cmd, "d %10s  %s/", "-", entry->name);
        } else {
            cli_cmd_println(self->cmd, "- %10u  %s", entry->size, entry->name);
        }
    } else {
        cli_cmd_println(self->cmd, "%s%s", entry->name, is_dir ? "/" : "");
    }
}

static code_t __fs_ls_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_ls_t *self = (fs_cmd_ls_t *)impl;
    self->cmd = cmd;

    cli_cmd_get_bool(cmd, "--all", "-a", &self->list_all, false);
    cli_cmd_get_bool(cmd, "--long", "-l", &self->long_format, false);
    cli_cmd_get_str_opt(cmd, "path", NULL, &self->path, ".");

    return CODE_SUCCESS;
}

static code_t __fs_ls_cmd_invoke(impl_t impl) {
    fs_cmd_ls_t *self = (fs_cmd_ls_t *)impl;

    fs_t *fs = NULL;
    char path[TSH_PATH_MAX + 1];
    try_fail(fs_cmd_resolve(self->cmd, self->path, &fs, path));

    fs_dir_entry_t entry;
    code_t result = fs_stat_path(fs, path, &entry);
    if (FAILURE) {
        return fs_cmd_fail_path(self->cmd, result, "cannot access", self->path);
    }

    if (!has_flags(entry.attrs, FS_ATTR_DIRECTORY)) {
        // a file: list the file itself
        __print_entry(self, &entry);
        return CODE_SUCCESS;
    }

    fs_desc_t *dir = NULL;
    result = fs_open(fs, path, FS_FLAG_READ, &dir);
    if (FAILURE) {
        return fs_cmd_fail_path(self->cmd, result, "cannot open directory", self->path);
    }
    fs_hnd_t hnd = dir->hnd;

    // entries come in the order the file system keeps them, they are not sorted
    while ((result = fs_read_dir(fs, hnd, &entry)) == CODE_SUCCESS) {
        // names that start with a dot are hidden, that includes "." and ".."
        if (entry.name[0] == '.' && !self->list_all) {
            continue;
        }
        __print_entry(self, &entry);
    }
    if (FAILURE) {
        result = fs_cmd_fail_path(self->cmd, result, "cannot read directory", self->path);
    } else {
        result = CODE_SUCCESS;
    }

    try(fs_close(fs, hnd));
    return result;
}

const cli_cmd_info_t fs_ls_cmd_info = {
    .name = "ls",
    .description = "List the content of a directory",
    .usage = "ls [-l] [-a] [PATH]",
    .help = "Lists the files and directories in PATH, or in the working directory without PATH. Directories end with a slash.",
    .impl_size = sizeof(fs_cmd_ls_t),
    .arg_count = 3,
    .args = {
        CLI_ARG_FLAG("--all", CLI_ARG_SHORT("-a"), .description = "Also show names that start with a dot"),
        CLI_ARG_FLAG("--long", CLI_ARG_SHORT("-l"), .description = "Show the type (d: directory) and the size in bytes"),
        CLI_ARG2("path", false, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, .datatype = DATATYPE_STRING, .description = "Directory or file to list"),
    },
    .parse_cmd = __fs_ls_cmd_parse,
    .invoke_cmd = __fs_ls_cmd_invoke,
};
