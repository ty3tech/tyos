#pragma once


#include "t3/modules/tsh/core.h"


typedef struct {
    cli_cmd_t *cmd;
} fs_cmd_lsblk_t;

typedef struct {
    cli_cmd_t *cmd;
    sindex_t storage_device_index;
    sindex_t partition_index;
    fs_impl_type_t fs_type;
    bool force;
} fs_cmd_format_t;

typedef struct {
    cli_cmd_t *cmd;
    sindex_t storage_device_index;
    sindex_t partition_index;
    fs_impl_type_t fs_type;
} fs_cmd_mount_t;

typedef struct {
    cli_cmd_t *cmd;
    index_t storage_device_index;
    char *path;
    bool list_all;
    bool long_format;
} fs_cmd_ls_t;

typedef struct {
    cli_cmd_t *cmd;
    index_t storage_device_index;
    const char *path;
    const char *mount_point;
} fs_cmd_unmount_t;


typedef struct {
    cli_cmd_t *cmd;
    sindex_t storage_device_index;
    sindex_t partition_index;
    bool force;
} fs_cmd_blktest_t;


typedef struct {
    cli_cmd_t *cmd;
    char *text;
    char *redirect;
    char *path;
} fs_cmd_echo_t;

typedef struct {
    cli_cmd_t *cmd;
    char *path;
} fs_cmd_cat_t;


extern fs_t file_systems[BOARD_STORAGE_DEVICE_COUNT];
extern const cli_cmd_info_t fs_format_cmd_info;
extern const cli_cmd_info_t fs_mount_cmd_info;
extern const cli_cmd_info_t fs_lsblk_cmd_info;
extern const cli_cmd_info_t fs_blktest_cmd_info;
extern const cli_cmd_info_t fs_echo_cmd_info;
extern const cli_cmd_info_t fs_cat_cmd_info;


/**
 * The file system that commands taking a path work on: the first mounted one.
 * If nothing is mounted it tells the user on the cli and fails with CODE_INVALID_STATE.
 */
code_t fs_cmd_get_mounted(cli_cmd_t *cmd, fs_t **out_fs);
/**
 * "DEVICE/PARTITION" for messages, written to buf. If the indexes are not valid it tells
 * the user on the cli and returns NULL.
 */
const char *fs_cmd_partition_name(cli_cmd_t *cmd, index_t storage_device_index, index_t partition_index, char *buf, len_t buf_len);
code_t fs_cmd_parse_lfs_config(index_t storage_device_index, index_t partition_index, fs_config_t *fs_cfg, fs_t **out_fs);


__decl_initializer__(tsh_fs);