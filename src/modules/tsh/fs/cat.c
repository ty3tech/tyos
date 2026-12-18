#include "t3/modules/tsh/fs.h"


// cat FILE     print the content of FILE

#define CAT_CHUNK_SIZE 64

static code_t __fs_cat_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_cat_t *self = (fs_cmd_cat_t *)impl;
    self->cmd = cmd;

    try_fail(cli_cmd_get_str_req(cmd, "file", NULL, &self->path));
    return CODE_SUCCESS;
}

static code_t __fs_cat_cmd_invoke(impl_t impl) {
    fs_cmd_cat_t *self = (fs_cmd_cat_t *)impl;

    fs_t *fs = NULL;
    char path[TSH_PATH_MAX + 1];
    try_fail(fs_cmd_resolve(self->cmd, self->path, &fs, path));

    fs_desc_t *file = NULL;
    code_t open_result = fs_open(fs, path, FS_FLAG_READ, &file);
    if (open_result == CODE_NOT_FOUND) {
        return cli_cmd_fail(self->cmd, open_result, "%s: No such file or directory", self->path);
    } else if (IS_FAILURE(open_result)) {
        return cli_cmd_fail(self->cmd, open_result, "%s: failed to open (%s)", self->path, code_to_string(open_result));
    }
    fs_hnd_t hnd = file->hnd;

    code_t result = CODE_SUCCESS;

    if (fs_is_dir(file)) {
        result = cli_cmd_fail(self->cmd, CODE_INVALID_PARAM, "%s: Is a directory", self->path);
    } else {
        char buf[CAT_CHUNK_SIZE + 1];
        len_t offset = 0;

        while (true) {
            vlen_t read = fs_read(fs, hnd, buf, offset, CAT_CHUNK_SIZE);
            if (read < 0) {
                result = cli_cmd_fail(self->cmd, (code_t)read, "%s: read failed at offset %u", self->path, offset);
                break;
            }
            if (read == 0) {
                break;
            }
            // TODO: this prints text. bytes that are 0 end the chunk early.
            buf[read] = '\0';
            cli_cmd_print(self->cmd, "%s", buf);
            offset += read;
        }
    }

    try(fs_close(fs, hnd));
    return result;
}

const cli_cmd_info_t fs_cat_cmd_info = {
    .name = "cat",
    .description = "Print the content of a file",
    .usage = "cat FILE",
    .help = "Prints the content of FILE as text. A file system must be mounted (see mount).",
    .impl_size = sizeof(fs_cmd_cat_t),
    .arg_count = 1,
    .args = {
        CLI_ARG_POS("file", .datatype = DATATYPE_STRING, .description = "File to print"),
    },
    .parse_cmd = __fs_cat_cmd_parse,
    .invoke_cmd = __fs_cat_cmd_invoke,
};
