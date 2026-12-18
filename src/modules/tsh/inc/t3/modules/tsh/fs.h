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
    char *path;
    bool list_all;
    bool long_format;
} fs_cmd_ls_t;

typedef struct {
    cli_cmd_t *cmd;
} fs_cmd_unmount_t;

typedef struct {
    cli_cmd_t *cmd;
} fs_cmd_pwd_t;

typedef struct {
    cli_cmd_t *cmd;
    char *path;
} fs_cmd_cd_t;

typedef struct {
    cli_cmd_t *cmd;
    char *path;
    bool parents;
} fs_cmd_mkdir_t;

// rm and rmdir
typedef struct {
    cli_cmd_t *cmd;
    char *path;
} fs_cmd_rm_t;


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
extern const cli_cmd_info_t fs_ls_cmd_info;
extern const cli_cmd_info_t fs_umount_cmd_info;
extern const cli_cmd_info_t fs_pwd_cmd_info;
extern const cli_cmd_info_t fs_cd_cmd_info;
extern const cli_cmd_info_t fs_mkdir_cmd_info;
extern const cli_cmd_info_t fs_rm_cmd_info;
extern const cli_cmd_info_t fs_rmdir_cmd_info;


/**
 * The file system that commands taking a path work on: the first mounted one.
 * If nothing is mounted it tells the user on the cli and fails with CODE_INVALID_STATE.
 */
code_t fs_cmd_get_mounted(cli_cmd_t *cmd, fs_t **out_fs);
/**
 * What every command that takes a path starts with: the mounted file system, and the
 * path as the file system wants it (absolute, see tsh_resolve_path). Use @path as typed
 * in messages and @out_path (TSH_PATH_MAX + 1 bytes) in fs calls. Tells the user on the
 * cli when it fails.
 */
code_t fs_cmd_resolve(cli_cmd_t *cmd, const char *path, fs_t **out_fs, char *out_path);
/**
 * Report a failed fs call on a path the way shell commands do ("cat: /x: No such file or
 * directory"). @what is put before the path if not NULL ("cannot remove").
 * @return @code
 */
code_t fs_cmd_fail_path(cli_cmd_t *cmd, code_t code, const char *what, const char *path);
/**
 * Call after a mount or unmount: puts the session back at "/" and updates its prompt.
 */
void fs_cmd_mount_changed(cli_cmd_t *cmd);
/**
 * "DEVICE/PARTITION" for messages, written to buf. If the indexes are not valid it tells
 * the user on the cli and returns NULL.
 */
const char *fs_cmd_partition_name(cli_cmd_t *cmd, index_t storage_device_index, index_t partition_index, char *buf, len_t buf_len);
code_t fs_cmd_create_fs_config(cli_cmd_t *cmd, fs_impl_type_t fs_type, index_t storage_device_index, 
    index_t partition_index, fs_config_t *fs_cfg, char out_name[STORAGE_PARTITION_NAME_MAX_LEN], fs_t **out_fs);

__decl_initializer__(tsh_fs);