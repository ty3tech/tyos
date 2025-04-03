#include "t3/modules/tsh/fs.h"


fs_t file_systems[BOARD_STORAGE_DEVICE_COUNT];


__initializer__(tsh_fs, 
    __initialize__(cli);
    cli_cmd_register(&fs_format_cmd_info);
    cli_cmd_register(&fs_mount_cmd_info);
);