#include "t3/modules/tsh/fs.h"




static code_t __fs_mount_cmd_invoke(impl_t impl) {
    fs_cmd_mount_t *cmd = (fs_cmd_mount_t *)impl;
    code_t result = CODE_SUCCESS;

    if (cmd->fs_type == FS_IMPL_LITTLEFS) {
        fs_config_t fs_cfg = {0};
        fs_t *fs = NULL;
        if_not_try(fs_cmd_parse_lfs_config(cmd->storage_device_index, cmd->partition_index, &fs_cfg, &fs)) {
            return error(CODE_INVALID_PARAM, "fs_format_cmd_invoke: failed to parse lfs config");
        }
        
        result = fs_mount(fs);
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

static code_t __fs_mount_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_mount_t *self = (fs_cmd_mount_t *)impl;
    self->cmd = cmd;

    char *fs_type;
    try_fail(cli_cmd_get_str_req(cmd, "--fs", "-f", &fs_type));
    cli_cmd_get_int16(cmd, "--device", "-d", (sindex_t *)&self->storage_device_index, BOARD_STORAGE_DEVICE_COUNT == 1 ? 0 : -1);
    cli_cmd_get_int16(cmd, "--partition", "-p", (sindex_t *)&self->partition_index, BOARD_STORAGE_PARTITION_COUNT == 1 ? 0 : -1);

    if (strcmp(fs_type, "lfs") == 0) {
        self->fs_type = FS_IMPL_LITTLEFS;
    } else if (strcmp(fs_type, "fatfs") == 0) {
        self->fs_type = FS_IMPL_FATFS;
    } else {
        return error(CODE_INVALID_PARAM, "fs_format_cmd_parse: invalid fs type %s", fs_type);
    }
    if (self->storage_device_index < 0 || self->storage_device_index >= sys.board->storage_device_count) {
        return error(CODE_INVALID_PARAM, "fs_format_cmd_parse: invalid storage device index %d", self->storage_device_index);
    }
    return CODE_SUCCESS;
}

const cli_cmd_info_t fs_mount_cmd_info = {
    .name = "mount",
    .description = "Mount a filesystem",
    .usage = "mount [--fs <fs_type>] [--device <device_index>] path",
    .help = "Mount a filesystem at the given path. The filesystem type can be specified with --type. The device index can be specified with --device.",
    .impl_size = sizeof(fs_cmd_mount_t),
    .arg_count = 3,
    .args = {
        CLI_ARG("--fs", CLI_ARG_DEFAULT("lfs"), CLI_ARG_VALID("lfs", "fatfs"), .description = "File system type"),
        CLI_ARG1("--device", BOARD_STORAGE_DEVICE_COUNT > 1, .short_name = "-d", .datatype = DATATYPE_INT16, CLI_ARG_DEFAULT("0"), CLI_ARG_VALID("0 - " STR(BOARD_STORAGE_DEVICE_COUNT - 1)), .description = "Storage device index"),
        CLI_ARG1("--partition", BOARD_STORAGE_PARTITION_COUNT > 1, .short_name = "-p", .datatype = DATATYPE_UINT, CLI_ARG_DEFAULT("0"), CLI_ARG_VALID("0 - " STR(BOARD_STORAGE_PARTITION_COUNT - 1)), .description = "Storage device index"),
    },
    .parse_cmd = __fs_mount_cmd_parse,
    .invoke_cmd = __fs_mount_cmd_invoke,
};

