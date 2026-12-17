#include "t3/modules/tsh/fs.h"



#include "littlefs/lfs.h"


fs_t file_systems[BOARD_STORAGE_DEVICE_COUNT];



code_t fs_cmd_parse_lfs_config(index_t storage_device_index, index_t partition_index, fs_config_t *fs_cfg, fs_t **out_fs) {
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
}

STARTUP_TASK(__register_tsh_fs_cmds, PRIORITY_MIN, NULL);