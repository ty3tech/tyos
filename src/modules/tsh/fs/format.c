#include "t3/modules/tsh/fs.h"




static code_t __fs_format_cmd_invoke(impl_t impl) {
    fs_cmd_format_t *self = (fs_cmd_format_t *)impl;

    storage_device_t *storage = &sys.board->storage_devices[self->storage_device_index];
    fs_t *fs = &file_systems[self->storage_device_index];

    if (self->fs_type == FS_IMPL_LITTLEFS) {
        fs_config_t fs_cfg = FS_CONFIG(
            .storage = &sys.board->storage_devices[self->storage_device_index]
        );
        
        struct lfs_config *lfs_cfg = hashtable_get(&sh_local.state, "lfs_cfg");
        if (lfs_cfg == NULL) {
            lfs_cfg = mem->alloc(sizeof(struct lfs_config));
            if (lfs_cfg == NULL) {
                return error(CODE_ALLOC_FAIL, "fs_cmd_mount: failed to allocate lfs_cfg");
            }
            hashtable_set(&sh_local.state, "lfs_cfg", lfs_cfg);
        }
        
        lfs_config_init(lfs_cfg, &fs_cfg);
        code_t result = fs_init_littlefs(fs, &fs_cfg);

        if (result == CODE_SUCCESS) {
            info("fs_cmd_mount: initialized filesystem");
        } else {
            return error(result, "fs_cmd_mount: failed to initialize filesystem");
        }

        bool already_formatted = false;
        result = fs_mount(fs);
        if (result == CODE_SUCCESS) {
            already_formatted = true;
            info("fs_cmd_mount: successfully mounted filesystem");
            try_fail(fs_unmount(fs));
        } else if (result == CODE_CORRUPT) {
            info("fs_cmd_mount: filesystem is either unformatted or corrupt.");
        } else {
            return error(result, "fs_cmd_mount: failed to mount filesystem");
        }

        if (already_formatted && !self->force) {
            // TODO: prompt user to format and overwrite existing filesystem
        }
        
        lfs_config_init(lfs_cfg, &fs_cfg);
        result = fs_init_littlefs(fs, &fs_cfg);
        result = fs_format(fs);

        if (result == CODE_SUCCESS) {
            info("fs_cmd_mount: successfully formatted filesystem");
        } else {
            fs_dispose(fs);
            return error(result, "fs_cmd_mount: failed to format filesystem");
        }

        return CODE_SUCCESS;
    } else {
        return error(CODE_UNIMPLEMENTED, "fs_format_cmd_invoke: fs type %d not implemented", self->fs_type);
    }
}

static code_t __fs_format_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_format_t *self = (fs_cmd_format_t *)impl;
    self->cmd = cmd;

    char *fs_type;
    try_fail(cli_cmd_get_str_req(cmd, "--fs", "-f", &fs_type));
    cli_cmd_get_bool(cmd, "--force", NULL, &self->force, false);
    cli_cmd_get_int(cmd, "--device", "-d", (int *)&self->storage_device_index, 0);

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

const cli_cmd_info_t fs_format_cmd_info = {
    .name = "format",
    .description = "Format a filesystem",
    .usage = "format [--type <fs_type>] [--device <device_index>]",
    .help = "Format a filesystem at the given path. The filesystem type can be specified with --type. The device index can be specified with --device.",
    .impl_size = sizeof(fs_cmd_format_t),
    .arg_count = 3,
    .args = {
        CLI_ARG("--fs", CLI_ARG_DEFAULT("lfs"), CLI_ARG_VALID("lfs", "fatfs"), .description = "File system type"),
        CLI_ARG("--device", .short_name = "-d", .datatype = DATATYPE_UINT, CLI_ARG_DEFAULT("0"), CLI_ARG_VALID("0 - " STR(BOARD_STORAGE_DEVICE_COUNT)), .description = "Storage device index"),
        CLI_ARG_FLAG("--force", .short_name = "-f", .datatype = DATATYPE_BOOL, CLI_ARG_DEFAULT("0"), CLI_ARG_VALID("0 - " STR(BOARD_STORAGE_DEVICE_COUNT)), .description = "Storage device index"),
    },
    .parse_cmd = __fs_format_cmd_parse,
    .invoke_cmd = __fs_format_cmd_invoke,
};
