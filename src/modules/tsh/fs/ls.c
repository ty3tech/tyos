#include "t3/modules/tsh/fs.h"




static code_t __fs_ls_cmd_invoke(impl_t impl) {
    fs_cmd_mount_t *cmd = (fs_cmd_mount_t *)impl;
    code_t result = CODE_SUCCESS;

    if (cmd->fs_type == FS_IMPL_LITTLEFS) {
        fs_config_t fs_cfg = {0};
        fs_t *fs = NULL;
        if_not_try(fs_cmd_parse_lfs_config(cmd->storage_device_index, cmd->partition_index, &fs_cfg, &fs)) {
            return error(CODE_INVALID_PARAM, "fs_format_cmd_invoke: failed to parse lfs config");
        }

        // TODO: implement 

        if (result == CODE_SUCCESS) {
            info("fs_cmd_mount: successfully mounted filesystem");
            // try_fail(fs_unmount(fs));
        } else if (result == CODE_CORRUPT) {
            info("fs_cmd_mount: filesystem is either unformatted or corrupt.");
        } else {
            return error(result, "fs_cmd_mount: failed to mount filesystem");
        }

        return CODE_SUCCESS;
    } else {
        return error(CODE_UNIMPLEMENTED, "fs_format_cmd_invoke: fs type %d not implemented", cmd->fs_type);
    }
}

static code_t __fs_ls_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_ls_t *self = (fs_cmd_ls_t *)impl;
    self->cmd = cmd;

    char *fs_type;
    try_fail(cli_cmd_get_str_req(cmd, "--fs", "-f", &fs_type));
    cli_cmd_get_bool(cmd, "--all", "-a", &self->list_all, false);
    cli_cmd_get_bool(cmd, "--long", "-l", &self->long_format, false);
    cli_cmd_get_str_opt(cmd, "path", NULL, &self->path, ".");

    return CODE_SUCCESS;
}

const cli_cmd_info_t fs_ls_cmd_info = {
    .name = "ls",
    .description = "List information about the FILEs (the current directory by default).",
    .usage = "ls [OPTION]... [FILE]...",
    .help = "List information about the FILEs (the current directory by default).",
    .impl_size = sizeof(fs_cmd_ls_t),
    .arg_count = 3,
    .args = {
        CLI_ARG_FLAG("--all", CLI_ARG_SHORT("-a"), .description = "Show all files, including hidden files and .files"),
        CLI_ARG_FLAG("--long", CLI_ARG_SHORT("-l"), .description = "Show long-list format."),
        CLI_ARG_POS("path", .datatype = DATATYPE_STRING, .description = "Path to list, defaults to current directory"),
    },
    .parse_cmd = __fs_ls_cmd_parse,
    .invoke_cmd = __fs_ls_cmd_invoke,
};

