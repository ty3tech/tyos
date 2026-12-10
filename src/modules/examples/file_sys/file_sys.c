#include "t3/modules/examples/file_sys/module.h"
#include "t3/core/stream.h"
#include "t3/io/uart.h"
#include "t3/io/fs.h"



static char __uart_buf[256];
static fs_t __fs[BOARD_STORAGE_DEVICE_COUNT];
static struct lfs_config __lfs_cfg;

typedef struct {
    cli_cmd_t *cmd;
} fs_cmd_lsblk_t;

typedef struct {
    cli_cmd_t *cmd;
    index_t storage_device_index;
    index_t partition_index;
    fs_impl_type_t fs_type;
} fs_cmd_mount_t;

typedef struct {
    cli_msg_t *cmd;
    index_t storage_device_index;
    const char *path;
    const char *mount_point;
} fs_cmd_unmount_t;

typedef struct {
    cli_cmd_t *cmd;
    index_t storage_device_index;
    const char *partition_name;
    index_t partition_index;
    fs_impl_type_t fs_type;
    bool force;
} fs_cmd_format_t;



static code_t __fs_format_cmd_invoke(impl_t impl) {
    fs_cmd_format_t *self = (fs_cmd_format_t *)impl;

    storage_device_t *storage = &sys.board->storage_devices[self->storage_device_index];
    fs_t *fs = &__fs[self->storage_device_index];

    if (self->fs_type == FS_IMPL_LITTLEFS) {
        fs_config_t fs_cfg = FS_CONFIG(
            .storage = &sys.board->storage_devices[self->storage_device_index]
        );
        __lfs_cfg = (struct lfs_config){0};
        lfs_config_init(&__lfs_cfg, &fs_cfg);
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
        
        __lfs_cfg = (struct lfs_config){0};
        lfs_config_init(&__lfs_cfg, &fs_cfg);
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

static cli_cmd_info_t fs_format_cmd_info = {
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




static code_t __fs_mount_cmd_invoke(impl_t impl) {
    fs_cmd_mount_t *self = (fs_cmd_mount_t *)impl;

    storage_device_t *storage = &sys.board->storage_devices[self->storage_device_index];
    fs_t *fs = &__fs[self->storage_device_index];

    if (self->fs_type == FS_IMPL_LITTLEFS) {
        fs_config_t fs_cfg = FS_CONFIG(
            .storage = &sys.board->storage_devices[self->storage_device_index],
        );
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

        return CODE_SUCCESS;
    } else {
        return error(CODE_UNIMPLEMENTED, "fs_format_cmd_invoke: fs type %d not implemented", self->fs_type);
    }
}

static code_t __fs_mount_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_mount_t *self = (fs_cmd_mount_t *)impl;
    self->cmd = cmd;

    char *fs_type;
    try_fail(cli_cmd_get_str_req(cmd, "--fs", "-f", &fs_type));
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

static cli_cmd_info_t fs_mount_cmd_info = {
    .name = "mount",
    .description = "Mount a filesystem",
    .usage = "mount [--fs <fs_type>] [--device <device_index>] path",
    .help = "Mount a filesystem at the given path. The filesystem type can be specified with --type. The device index can be specified with --device.",
    .impl_size = sizeof(fs_cmd_mount_t),
    .arg_count = 2,
    .args = {
        CLI_ARG("--fs", CLI_ARG_DEFAULT("lfs"), CLI_ARG_VALID("lfs", "fatfs"), .description = "File system type"),
        CLI_ARG("--device", .short_name = "-d", .datatype = DATATYPE_UINT, CLI_ARG_DEFAULT("0"), CLI_ARG_VALID("0 - " STR(BOARD_STORAGE_DEVICE_COUNT)), .description = "Storage device index"),
    },
    .parse_cmd = __fs_mount_cmd_parse,
    .invoke_cmd = __fs_mount_cmd_invoke,
};


static code_t __fs_lsblk_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    return CODE_SUCCESS;
}

static code_t __fs_lsblk_cmd_invoke(impl_t impl) {
    return CODE_SUCCESS;
}

static cli_cmd_info_t fs_lsblk_cmd_info = {
    .name = "lsblk",
    .description = "List block devices",
    .usage = "lsblk",
    .help = "List all available block devices.",
    .impl_size = sizeof(fs_cmd_lsblk_t),
    .arg_count = 0,
    .args = {
    },
    .parse_cmd = __fs_lsblk_cmd_parse,
    .invoke_cmd = __fs_lsblk_cmd_invoke,
};



// static code_t __fs_cmd_mount(fs_cmd_mount_t *cmd) {
//     if (cmd->fs_type == FS_IMPL_NONE) {
//         return error(CODE_INVALID_PARAM, "fs_cmd_mount: FS_IMPL_NONE is not a valid file system");
// #if OS_CAPS(IO_LITTLEFS)
//     } else if (cmd->fs_type == FS_IMPL_LITTLEFS) {
//         fs_t *fs = &__fs[cmd->storage_device_index];
//         fs_config_t fs_cfg = FS_CONFIG(
//             .storage = &sys.board->storage_devices[cmd->storage_device_index]
//         );
//         // struct lfs_config lfs_cfg = {0};
//         // lfs_config_setup(&lfs_cfg, &fs_cfg);
//         code_t result = fs_init_littlefs(fs, &fs_cfg);

//         if (result == CODE_SUCCESS) {
//             info("fs_cmd_mount: initialized filesystem");
//         }

//         result = fs_mount(fs);

//         if (result == CODE_SUCCESS) {
//             info("fs_cmd_mount: mounted filesystem");
//         } else if (result == CODE_CORRUPT) {
//             info("fs_cmd_mount: filesystem is either unformatted or corrupt. you must first format the filesystem before mounting.");
//         } else {
//             return error(result, "fs_cmd_mount: failed to mount filesystem");
//         }
// #endif
//     } else {
//         return error(CODE_UNIMPLEMENTED, "fs_cmd_mount: fs type %d not implemented", cmd->fs_type);
//     }
//     return CODE_SUCCESS;
// }

// static code_t __fs_cmd_handler(cli_msg_t *cmd) {
//     if (strncmp(cmd->name, "mount", CLI_ARG_MAX_LEN) == 0) {
//         // if (cmd->arg_count < 2) {
//         //     return error(CODE_INVALID_PARAM, "fs_cmd_mount: not enough arguments");
//         // }

//         fs_cmd_mount_t mount_cmd = {
//             .cmd = cmd,
//             .fs_type = FS_IMPL_LITTLEFS,
//         };
//         // mount_cmd.mount_point = cmd->args[cmd->arg_count - 1];
//         // mount_cmd.path = cmd->args[cmd->arg_count - 2];

//         for (int i = 0; i < cmd->arg_count - 2; i++) {
//             if (strncmp(cmd->args[i], "--type", CLI_ARG_MAX_LEN) == 0) {
//                 if (i + 1 >= cmd->arg_count) {
//                     return error(CODE_INVALID_PARAM, "fs_cmd_mount: missing fs type");
//                 }
//                 if (cmd->args[++i] == "lfs") {
// #if OS_CAPS(IO_LITTLEFS)
//                     mount_cmd.fs_type = FS_IMPL_LITTLEFS;
// #else
//                     return error(CODE_UNIMPLEMENTED, "fs_cmd_mount: lfs not enabled in OS_CAPS");
// #endif
//                 } else {
//                     return error(CODE_INVALID_PARAM, "fs_cmd_mount: invalid or uninmplemented fs type %s", cmd->args[i]);
//                 }
//                 fs_cmd_mount_t *mount_cmd = (fs_cmd_mount_t *)cmd->args[i + 1];
//                 mount_cmd->fs_type = atoi(cmd->args[i + 2]);
//             } else if (strncmp(cmd->args[i], "--device", CLI_ARG_MAX_LEN) == 0) {
//                 if (i + 1 >= cmd->arg_count) {
//                     return error(CODE_INVALID_PARAM, "fs_cmd_mount: missing device index");
//                 }
//                 mount_cmd.storage_device_index = atoi(cmd->args[i + 1]);
//                 if (mount_cmd.storage_device_index < 0 || mount_cmd.storage_device_index >= sys.board->storage_device_count) {
//                     return error(CODE_INVALID_PARAM, "fs_cmd_mount: invalid storage device index %d", mount_cmd.storage_device_index);
//                 }
//             } else {
//                 return error(CODE_INVALID_PARAM, "fs_cmd_mount: invalid argument %s", cmd->args[i]);
//             }
//         }

//         return __fs_cmd_mount(&mount_cmd);
//     } else {
//         return error(CODE_UNIMPLEMENTED, "fs_cmd_handler: unknown or unimplemented command: %s", cmd->name);
//     }

//     return CODE_UNHANDLED;
// }

static void __cli_reader_unknown_handler(event_args_t *eargs) {
    cli_reader_t *cli_reader = (cli_reader_t *)eargs->state;
    cli_msg_t *msg = (cli_msg_t *)eargs->args;

    error(CODE_INVALID_ARGS, "received unknown cmd or msg: %s", msg->name);
}

static void __cli_reader_cmd_handler(event_args_t *eargs) {
    cli_reader_t *cli_reader = (cli_reader_t *)eargs->state;
    cli_msg_t *cmd = (cli_msg_t *)eargs->args;
    if (cmd != NULL) {
        verbose("CLI_CMD: %s", cmd->name);
        for (int i = 0; i < cmd->arg_count; i++) {
            verbose("CLI_ARG[%d]: %s", i, cmd->args[i]);
        }

        // try(__fs_cmd_handler(cmd));
    }
}

static void __cli_reader_msg_handler(event_args_t *eargs) {
    cli_reader_t *cli_reader = (cli_reader_t *)eargs->state;
    cli_msg_t *msg = (cli_msg_t *)eargs->args;
    if (msg != NULL) {
        verbose("CLI_MSG: %s", msg->name);
        for (int i = 0; i < msg->arg_count; i++) {
            verbose("CLI_ARG[%d]: %s", i, msg->args[i]);
        }

    }
}

// TODO: implement all of this in a non-example module that acts as the built-in system shell (tsh?)
// it will register all enabled built-in commands, and user modules can extend that with their own
// it will also allow access to the file system and other system services
code_t file_sys_init() {
    cli_cmd_register(&fs_format_cmd_info);
    cli_cmd_register(&fs_lsblk_cmd_info);
    cli_cmd_register(&fs_mount_cmd_info);
    
    uart_t *uart = board_get_uart(sys.board, 0);
    if (uart == NULL) {
        return error(CODE_NOT_FOUND, "file_sys_init: failed to get uart");
    }
    uart_config_t uart_cfg = UART_CONFIG();
    // uart_cfg.use_fifo = false;
    uart_activate(uart,
        board_get_pin(sys.board, 0, PIN_NUM_SCHEME_GPIO), // tx
        board_get_pin(sys.board, 1, PIN_NUM_SCHEME_GPIO), // rx
        &uart_cfg);
    // event_manager_subscribe(&uart->stream.events, &STREAM_EVENT_RX, __uart_stream_rx_handler, NULL);
    uart_irq_enable(uart, true, true);

    cli_reader_config_t cli_cfg = CLI_READER_CONFIG();
    cli_cfg.auto_invoke_cmds = true;
    cli_cfg.auto_parse_cmds = true;
    cli_cfg.line_ending = CLI_LINE_ENDING_LF;
    try_fail(cli_reader_init(&file_sys_mod.cli_reader, &uart->stream, &cli_cfg));
    
    cli_init(&file_sys_mod.cli, &file_sys_mod.cli_reader, &file_sys_mod.cli_writer);

    // event_subscribe(&file_sys_mod.cli_reader.on_receive, __cli_reader_receive_handler, &file_sys_mod.cli_reader);
    // event_subscribe(&file_sys_mod.cli_reader.on_cmd, __cli_reader_cmd_handler, &file_sys_mod.cli_reader);
    event_subscribe(&file_sys_mod.cli_reader.on_unknown_msg, __cli_reader_unknown_handler, &file_sys_mod.cli_reader);
    
    return CODE_SUCCESS;
}

code_t file_sys_get_streams(stream_t **send, stream_t **recv) {
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t file_sys_start() {
    return CODE_SUCCESS;
}

code_t file_sys_enable(bool enabled) {
    return CODE_SUCCESS;
}

code_t file_sys_update() {
    return CODE_SUCCESS;
}

code_t file_sys_stop() {
    return CODE_SUCCESS;
}

code_t file_sys_dispose() {
    return CODE_SUCCESS;
}