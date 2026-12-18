#include "t3/modules/tsh/fs.h"


// umount       unmount the mounted file system

static code_t __fs_umount_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_unmount_t *self = (fs_cmd_unmount_t *)impl;
    self->cmd = cmd;
    return CODE_SUCCESS;
}

static code_t __fs_umount_cmd_invoke(impl_t impl) {
    fs_cmd_unmount_t *self = (fs_cmd_unmount_t *)impl;

    // TODO: there are no mount points yet, so there is nothing to choose: see fs_cmd_get_mounted
    fs_t *fs = NULL;
    try_fail(fs_cmd_get_mounted(self->cmd, &fs));

    const char *dev_name = fs->partition->device != NULL ? fs->partition->device->name : "?";
    const char *part_name = fs->partition->name;

    code_t result = fs_unmount(fs);
    if (FAILURE) {
        return cli_cmd_fail(self->cmd, result, "failed to unmount (%s). See the log for details.", code_to_string(result));
    }

    fs_cmd_mount_changed(self->cmd);
    return cli_cmd_println(self->cmd, "unmounted %s/%s", dev_name, part_name);
}

const cli_cmd_info_t fs_umount_cmd_info = {
    .name = "umount",
    .description = "Unmount the file system",
    .usage = "umount",
    .help = "Unmounts the mounted file system. Files can't be used until it is mounted again.",
    .impl_size = sizeof(fs_cmd_unmount_t),
    .arg_count = 0,
    .parse_cmd = __fs_umount_cmd_parse,
    .invoke_cmd = __fs_umount_cmd_invoke,
};
