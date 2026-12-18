#include "t3/modules/tsh/fs.h"




static code_t __fs_mount_cmd_invoke(impl_t impl) {
    fs_cmd_mount_t *cmd = (fs_cmd_mount_t *)impl;

    if (cmd->fs_type != FS_IMPL_LITTLEFS) {
        return cli_cmd_fail(cmd->cmd, CODE_UNIMPLEMENTED, "only the lfs file system is supported so far");
    }

    char name[48];
    if (fs_cmd_partition_name(cmd->cmd, cmd->storage_device_index, cmd->partition_index, name, sizeof(name)) == NULL) {
        return CODE_INVALID_PARAM;
    }

    fs_config_t fs_cfg = {0};
    fs_t *fs = NULL;
    if_not_try(fs_cmd_parse_lfs_config(cmd->storage_device_index, cmd->partition_index, &fs_cfg, &fs)) {
        return cli_cmd_fail(cmd->cmd, _os_code, "failed to set up lfs on %s", name);
    }
    
    code_t result = fs_mount(fs);
    if (result == CODE_CORRUPT) {
        return cli_cmd_fail(cmd->cmd, result, "%s holds no lfs file system. Create one with: format -p %i", name, cmd->partition_index);
    } else if (FAILURE) {
        return cli_cmd_fail(cmd->cmd, result, "failed to mount %s (%s)", name, code_to_string(result));
    }

    fs_cmd_mount_changed(cmd->cmd);
    cli_cmd_println(cmd->cmd, "mounted lfs on %s", name);
    return CODE_SUCCESS;
}

static code_t __fs_mount_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_mount_t *self = (fs_cmd_mount_t *)impl;
    self->cmd = cmd;

    char *fs_type;
    try_fail(cli_cmd_get_str_req(cmd, "--fs", NULL, &fs_type));
    cli_cmd_get_int16(cmd, "--device", "-d", (sindex_t *)&self->storage_device_index, BOARD_STORAGE_DEVICE_COUNT == 1 ? 0 : -1);
    cli_cmd_get_int16(cmd, "--partition", "-p", (sindex_t *)&self->partition_index, BOARD_STORAGE_PARTITION_COUNT == 1 ? 0 : -1);

    if (strcmp(fs_type, "lfs") == 0) {
        self->fs_type = FS_IMPL_LITTLEFS;
    } else if (strcmp(fs_type, "fatfs") == 0) {
        self->fs_type = FS_IMPL_FATFS;
    } else {
        return cli_cmd_fail(cmd, CODE_INVALID_PARAM, "unknown file system type '%s'", fs_type);
    }
    if (self->storage_device_index < 0 || self->storage_device_index >= sys.board->storage_device_count) {
        return cli_cmd_fail(cmd, CODE_INVALID_PARAM, "no storage device %d. See lsblk.", self->storage_device_index);
    }
    return CODE_SUCCESS;
}

const cli_cmd_info_t fs_mount_cmd_info = {
    .name = "mount",
    .description = "Mount a filesystem",
    .usage = "mount [--fs TYPE] [-d DEVICE] -p PARTITION",
    .help = "Mounts the file system on a partition, so that commands like cat and echo can use it. Devices and partitions are counted from 0, lsblk lists them. A mount does not survive a reset.",
    .impl_size = sizeof(fs_cmd_mount_t),
    .arg_count = 3,
    .args = {
        CLI_ARG("--fs", CLI_ARG_DEFAULT("lfs"), CLI_ARG_VALID("lfs", "fatfs"), .description = "File system type"),
        CLI_ARG1("--device", BOARD_STORAGE_DEVICE_COUNT > 1, .short_name = "-d", .datatype = DATATYPE_INT16, CLI_ARG_DEFAULT("0"), .description = "Storage device index"),
        CLI_ARG1("--partition", BOARD_STORAGE_PARTITION_COUNT > 1, .short_name = "-p", .datatype = DATATYPE_INT16, .description = "Partition index"),
    },
    .parse_cmd = __fs_mount_cmd_parse,
    .invoke_cmd = __fs_mount_cmd_invoke,
};

