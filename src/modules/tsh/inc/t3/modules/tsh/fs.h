#pragma once


#include "t3/modules/tsh/core.h"



typedef struct {
    cli_cmd_t *cmd;
    index_t storage_device_index;
    const char *partition_name;
    index_t partition_index;
    fs_impl_type_t fs_type;
    bool force;
} fs_cmd_format_t;

typedef struct {
    cli_cmd_t *cmd;
    index_t storage_device_index;
    fs_impl_type_t fs_type;
} fs_cmd_mount_t;

typedef struct {
    cli_msg_t *cmd;
    index_t storage_device_index;
    const char *path;
    const char *mount_point;
} fs_cmd_unmount_t;


extern fs_t file_systems[BOARD_STORAGE_DEVICE_COUNT];
extern const cli_cmd_info_t fs_format_cmd_info;
extern const cli_cmd_info_t fs_mount_cmd_info;


__decl_initializer__(tsh_fs);