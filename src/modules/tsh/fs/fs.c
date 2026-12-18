#include "t3/modules/tsh/fs.h"


fs_t file_systems[BOARD_STORAGE_DEVICE_COUNT];


#if OS_CAPS(IO_LITTLEFS)

#include "littlefs/lfs.h"

static code_t __fs_cmd_parse_lfs_config(index_t storage_device_index, index_t partition_index, fs_config_t *fs_cfg, fs_t **out_fs) {
    if (storage_device_index < 0 || storage_device_index >= sys.board->storage_device_count) {
        return error(CODE_INVALID_PARAM, "fs_format_cmd_invoke: invalid storage device index %d", storage_device_index);
    }
    storage_device_t *storage = &sys.board->storage_devices[storage_device_index];
    if (storage == NULL) {
        return error(CODE_NOT_FOUND, "fs_format_cmd_invoke: storage device %d not found", storage_device_index);
    }

    if (partition_index < 0 || partition_index >= storage->partition_count) {
        return error(CODE_INVALID_PARAM, "fs_format_cmd_invoke: invalid partition index %d", partition_index);
    }
    storage_partition_t *partition = &storage->partitions[partition_index];
    if (partition == NULL) {
        return error(CODE_NOT_FOUND, "fs_format_cmd_invoke: partition %d not found", partition_index);
    }

    fs_cfg->partition = partition;
    
    struct lfs_config *lfs_cfg = hashtable_get(&sh_local.state, "lfs_cfg");
    if (lfs_cfg == NULL) {
        lfs_cfg = mem->alloc0(sizeof(struct lfs_config));
        if (lfs_cfg == NULL) {
            return error(CODE_ALLOC_FAIL, "fs_cmd_mount: failed to allocate lfs_cfg");
        }
        hashtable_set(&sh_local.state, "lfs_cfg", lfs_cfg);
    }

    fs_t *fs = &file_systems[storage_device_index];

    // TODO: should this happen on every call or only if it hasn't been initialized yet?
    if_not_try_seq(
        lfs_config_init(lfs_cfg, fs_cfg),
        fs_init_littlefs(fs, fs_cfg)) {
        return error(_os_code, "failed to initialize lfs");
    }

    if (out_fs != NULL) {
        *out_fs = fs;
    }

    info("initialized lfs filesystem");

    return CODE_SUCCESS;
}

#endif

code_t fs_cmd_create_fs_config(cli_cmd_t *cmd, fs_impl_type_t fs_type, index_t storage_device_index, 
    index_t partition_index, fs_config_t *fs_cfg, char out_name[STORAGE_PARTITION_NAME_MAX_LEN], fs_t **out_fs) {
    // TODO: remove this once other file system types are supported
    if (fs_type != FS_IMPL_LITTLEFS) {
        return cli_cmd_fail(cmd, CODE_UNIMPLEMENTED, "only the lfs file system is supported so far");
    }

    if (fs_cmd_partition_name(cmd, storage_device_index, partition_index, out_name, STORAGE_PARTITION_NAME_MAX_LEN) == NULL) {
        // fs_cmd_partition_name sends the cli_failure itself, so we just return here
        return CODE_INVALID_PARAM;
    }

#if OS_CAPS(IO_LITTLEFS)
    if (fs_type == FS_IMPL_LITTLEFS) {
        if_not_try(__fs_cmd_parse_lfs_config(storage_device_index, partition_index, fs_cfg, out_fs)) {
            return cli_cmd_fail(cmd, _os_code, "failed to set up lfs on %s", out_name);
        }
    }
#endif
    else {
        return cli_cmd_fail(cmd, CODE_UNIMPLEMENTED, "invalid of unsupported file system type: %d", fs_type);
    }

    if (out_fs == NULL || *out_fs == NULL) {
        return cli_cmd_fail(cmd, CODE_INVALID_PARAM, "failed to find viable file system to format on %s", out_name);
    }

    return CODE_SUCCESS;
}

code_t fs_cmd_get_mounted(cli_cmd_t *cmd, fs_t **out_fs) {
    // TODO: there are no mount points yet, so a path can't say which file system it is on
    for (int i = 0; i < BOARD_STORAGE_DEVICE_COUNT; i++) {
        if (file_systems[i].is_mounted) {
            *out_fs = &file_systems[i];
            return CODE_SUCCESS;
        }
    }
    return cli_cmd_fail(cmd, CODE_INVALID_STATE, "no file system is mounted. Mount one first, e.g.: mount -p 1");
}

static bool __any_mounted() {
    for (int i = 0; i < BOARD_STORAGE_DEVICE_COUNT; i++) {
        if (file_systems[i].is_mounted) {
            return true;
        }
    }
    return false;
}

code_t fs_cmd_resolve(cli_cmd_t *cmd, const char *path, fs_t **out_fs, char *out_path) {
    try_fail(fs_cmd_get_mounted(cmd, out_fs));

    code_t result = tsh_resolve_path(tsh_session_of(cmd), path, out_path);
    if (FAILURE) {
        return cli_cmd_fail(cmd, result, "%s: File name too long", path);
    }
    return CODE_SUCCESS;
}

code_t fs_cmd_fail_path(cli_cmd_t *cmd, code_t code, const char *what, const char *path) {
    const char *reason = NULL;
    switch (code) {
        case CODE_NOT_FOUND: reason = "No such file or directory"; break;
        case CODE_DUPLICATE: reason = "File exists"; break;
        case CODE_INVALID_OPERATION: reason = "Directory not empty"; break;
        case CODE_INVALID_TYPE: reason = "Not a directory"; break;
        case CODE_INVALID_TARGET: reason = "Is a directory"; break;
        case CODE_INVALID_PATH: reason = "File name too long"; break;
        case CODE_OVERFLOW: reason = "No space left on device"; break;
        default: break;
    }

    if (reason == NULL) {
        // nothing a user can act on, the log has the details
        return cli_cmd_fail(cmd, code, "%s%s'%s': failed (%s). See the log for details.", what != NULL ? what : "", what != NULL ? " " : "", path, code_to_string(code));
    } else if (what != NULL) {
        return cli_cmd_fail(cmd, code, "%s '%s': %s", what, path, reason);
    }
    return cli_cmd_fail(cmd, code, "%s: %s", path, reason);
}

void fs_cmd_mount_changed(cli_cmd_t *cmd) {
    tsh_session_t *session = tsh_session_of(cmd);
    tsh_session_set_cwd(session, "/");
    tsh_session_update_prompt(session, __any_mounted());
}

const char *fs_cmd_partition_name(cli_cmd_t *cmd, index_t storage_device_index, index_t partition_index, char *buf, len_t buf_len) {
    if (storage_device_index < 0 || storage_device_index >= sys.board->storage_device_count ||
        partition_index < 0 || partition_index >= sys.board->storage_devices[storage_device_index].partition_count) {
        cli_cmd_fail(cmd, CODE_INVALID_PARAM, "no partition %lli on device %lli. See lsblk for the devices and partitions, counted from 0.", partition_index, storage_device_index);
        return NULL;
    }
    storage_device_t *dev = &sys.board->storage_devices[storage_device_index];
    snprintf(buf, buf_len, "%s/%s", dev->name, dev->partitions[partition_index].name);
    return buf;
}

static void __register_tsh_fs_cmds() {
    cli_cmd_register(&fs_format_cmd_info);
    cli_cmd_register(&fs_mount_cmd_info);
    cli_cmd_register(&fs_lsblk_cmd_info);
    cli_cmd_register(&fs_blktest_cmd_info);
    cli_cmd_register(&fs_echo_cmd_info);
    cli_cmd_register(&fs_cat_cmd_info);
    cli_cmd_register(&fs_ls_cmd_info);
    cli_cmd_register(&fs_umount_cmd_info);
    cli_cmd_register(&fs_pwd_cmd_info);
    cli_cmd_register(&fs_cd_cmd_info);
    cli_cmd_register(&fs_mkdir_cmd_info);
    cli_cmd_register(&fs_rm_cmd_info);
    cli_cmd_register(&fs_rmdir_cmd_info);
}

STARTUP_TASK(__register_tsh_fs_cmds, PRIORITY_MIN, NULL);