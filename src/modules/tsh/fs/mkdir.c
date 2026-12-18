#include "t3/modules/tsh/fs.h"


// mkdir [-p] DIR       create a directory

static code_t __fs_mkdir_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_mkdir_t *self = (fs_cmd_mkdir_t *)impl;
    self->cmd = cmd;

    cli_cmd_get_bool(cmd, "--parents", "-p", &self->parents, false);
    try_fail(cli_cmd_get_str_req(cmd, "dir", NULL, &self->path));
    return CODE_SUCCESS;
}

static code_t __fs_mkdir_cmd_invoke(impl_t impl) {
    fs_cmd_mkdir_t *self = (fs_cmd_mkdir_t *)impl;

    fs_t *fs = NULL;
    char path[TSH_PATH_MAX + 1];
    try_fail(fs_cmd_resolve(self->cmd, self->path, &fs, path));

    code_t result = fs_mkdir(fs, path, self->parents);
    if (FAILURE) {
        return fs_cmd_fail_path(self->cmd, result, "cannot create directory", self->path);
    }
    return CODE_SUCCESS;
}

const cli_cmd_info_t fs_mkdir_cmd_info = {
    .name = "mkdir",
    .description = "Create a directory",
    .usage = "mkdir [-p] DIR",
    .help = "Creates the directory DIR. The directory above it must exist, unless -p is given.",
    .impl_size = sizeof(fs_cmd_mkdir_t),
    .arg_count = 2,
    .args = {
        CLI_ARG_FLAG("--parents", CLI_ARG_SHORT("-p"), .description = "Create the directories above DIR as needed, no error if DIR exists"),
        CLI_ARG_POS("dir", .datatype = DATATYPE_STRING, .description = "Directory to create"),
    },
    .parse_cmd = __fs_mkdir_cmd_parse,
    .invoke_cmd = __fs_mkdir_cmd_invoke,
};
