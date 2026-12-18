#include "t3/modules/tsh/fs.h"


// pwd      print the working directory of the session

static code_t __fs_pwd_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_pwd_t *self = (fs_cmd_pwd_t *)impl;
    self->cmd = cmd;
    return CODE_SUCCESS;
}

static code_t __fs_pwd_cmd_invoke(impl_t impl) {
    fs_cmd_pwd_t *self = (fs_cmd_pwd_t *)impl;

    fs_t *fs = NULL;
    try_fail(fs_cmd_get_mounted(self->cmd, &fs));

    return cli_cmd_println(self->cmd, "%s", tsh_session_of(self->cmd)->cwd);
}

const cli_cmd_info_t fs_pwd_cmd_info = {
    .name = "pwd",
    .description = "Print the working directory",
    .usage = "pwd",
    .help = "Prints the directory that relative paths start from. Change it with cd.",
    .impl_size = sizeof(fs_cmd_pwd_t),
    .arg_count = 0,
    .parse_cmd = __fs_pwd_cmd_parse,
    .invoke_cmd = __fs_pwd_cmd_invoke,
};
