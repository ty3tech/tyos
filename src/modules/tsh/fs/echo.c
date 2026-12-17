#include "t3/modules/tsh/fs.h"
#include <string.h>


// echo TEXT              print TEXT
// echo TEXT > FILE       write TEXT and a newline to FILE, replacing what it holds
// echo TEXT >> FILE      add TEXT and a newline to the end of FILE
//
// tsh has no redirection of its own yet, so `>` and `>>` are plain arguments of this
// command. They need a space on both sides. Text with spaces goes in double quotes.

static code_t __fs_echo_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_echo_t *self = (fs_cmd_echo_t *)impl;
    self->cmd = cmd;

    cli_cmd_get_str_opt(cmd, "text", NULL, &self->text, "");
    cli_cmd_get_str_opt(cmd, "redirect", NULL, &self->redirect, NULL);
    cli_cmd_get_str_opt(cmd, "file", NULL, &self->path, NULL);

    if (self->redirect != NULL) {
        if (strcmp(self->redirect, ">") != 0 && strcmp(self->redirect, ">>") != 0) {
            return error(CODE_INVALID_PARAM, "echo: expected > or >> after the text, got '%s'. text with spaces needs double quotes.", self->redirect);
        }
        if (self->path == NULL) {
            return error(CODE_INVALID_PARAM, "echo: missing file name after %s", self->redirect);
        }
    }
    return CODE_SUCCESS;
}

static code_t __fs_echo_cmd_invoke(impl_t impl) {
    fs_cmd_echo_t *self = (fs_cmd_echo_t *)impl;

    if (self->redirect == NULL) {
        return cli_write(self->cmd->cli->writer, true, false, "%s", self->text);
    }

    fs_t *fs = NULL;
    try_fail(fs_cmd_get_mounted(&fs));

    bool append = strcmp(self->redirect, ">>") == 0;
    fs_desc_t *file = NULL;
    try_fail(fs_open(fs, self->path, FS_FLAG_WRITE | FS_FLAG_CREATE | (append ? FS_FLAG_APPEND : FS_FLAG_TRUNCATE), &file));
    fs_hnd_t hnd = file->hnd;

    len_t text_len = strlen(self->text);
    // offset of the next write. ignored for append: the file system writes at the end.
    len_t offset = 0;
    code_t result = CODE_SUCCESS;

    if (text_len > 0) {
        vlen_t written = fs_write(fs, hnd, self->text, offset, text_len);
        if (written != text_len) {
            result = error(written < 0 ? (code_t)written : CODE_IO_ERROR, "echo: wrote %lli of %u bytes to %s", written, text_len, self->path);
        }
        offset += text_len;
    }
    if (!IS_FAILURE(result)) {
        vlen_t written = fs_write(fs, hnd, "\n", offset, 1);
        if (written != 1) {
            result = error(written < 0 ? (code_t)written : CODE_IO_ERROR, "echo: failed to write the newline to %s", self->path);
        }
    }

    // the close is what commits the data, so its result counts
    code_t close_result = fs_close(fs, hnd);
    if (IS_FAILURE(close_result)) {
        return error(close_result, "echo: failed to close %s", self->path);
    }
    return result;
}

const cli_cmd_info_t fs_echo_cmd_info = {
    .name = "echo",
    .description = "Print a line of text, or write it to a file",
    .usage = "echo TEXT [> FILE | >> FILE]",
    .help = "Prints TEXT. With > FILE the text and a newline replace the content of FILE, with >> FILE they are added to its end. FILE is created if it does not exist. A file system must be mounted (see mount). Put text with spaces in double quotes, and spaces around > and >>.",
    .impl_size = sizeof(fs_cmd_echo_t),
    .arg_count = 3,
    .args = {
        CLI_ARG2("text", false, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, .datatype = DATATYPE_STRING, .description = "Text to print or write"),
        CLI_ARG2("redirect", false, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, .datatype = DATATYPE_STRING, CLI_ARG_VALID(">", ">>"), .description = "> to replace the file, >> to append to it"),
        CLI_ARG2("file", false, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, .datatype = DATATYPE_STRING, .description = "File to write to"),
    },
    .parse_cmd = __fs_echo_cmd_parse,
    .invoke_cmd = __fs_echo_cmd_invoke,
};
