# Writing a cli command

How a command for the cli (`src/os/core/cli.c`, API in `src/os/core/inc/t3/cli.h`) is put
together, where its output goes, and how help works. The tsh module
(`src/modules/tsh`) is the shell that uses it. Its file commands in
`src/modules/tsh/fs/` are small working examples: `cat.c` is the shortest.

Status: checked on the Pico 2 on 2026-12-17 with the tsh commands.

## Two outputs: the cli and the log

| | The cli | The log |
| --- | --- | --- |
| Who reads it | The person who typed the command | Whoever debugs the system |
| Port in tsh | UART1 (`TSH_CLI_UART_*` in `module.h`), in and out | UART0 |
| Written with | `cli_cmd_println`, `cli_cmd_print`, `cli_cmd_fail`, `cli_table_*` | `info()`, `warn()`, `error()`, `debug()` |

Rules for a command:

- **Everything that is the result of the command goes to the cli.** If a user would miss
  it when it is gone, it is output, not logging.
- **A failure is reported on the cli in one plain line**, in the form shell commands use:
  `cat: /nope: No such file or directory`. Say what went wrong and, if there is one, what
  to do about it (`Mount one first, e.g.: mount -p 1`). No function names, no stack
  traces, no numeric codes.
- **Logging stays as it is.** Lower layers keep calling `error()` with all the detail.
  `cli_cmd_fail` logs its line too, so the log has both.

## The calls

```c
code_t cli_cmd_println(cli_cmd_t *cmd, const char *format, ...);   // a line of output
code_t cli_cmd_print(cli_cmd_t *cmd, const char *format, ...);     // no newline
code_t cli_cmd_fail(cli_cmd_t *cmd, code_t code, const char *format, ...);
```

`cli_cmd_fail` prints `<command>: <message>` on the cli, logs the same line as an error
with `code`, and returns `code`, so a command returns it directly:

```c
if (open_result == CODE_NOT_FOUND) {
    return cli_cmd_fail(self->cmd, open_result, "%s: No such file or directory", self->path);
}
```

Without a `cli_cmd_t` at hand (code that only has the `cli_t`), use `cli_println` and
`cli_print`.

## What the reader does around a command

`__cli_reader_process_queue` runs each line that was typed:

| Situation | On the cli |
| --- | --- |
| Name is not a registered command | `nosuch: command not found. Type 'help' for a list of commands.` |
| `--help` or `-h` anywhere in the line | The help of the command. The command does not run. |
| Arguments don't match the command's `args` | One line saying which (`mount: unknown option '--bogus'`, `mount: missing option '--partition'`, `cat: missing argument 'file'`), then the usage line and `Try 'mount --help' for more information.` |
| `parse_cmd` returns a failure | What `parse_cmd` reported with `cli_cmd_fail`, or `<command>: invalid arguments`, then the usage hint |
| `invoke_cmd` returns a failure | What the command reported with `cli_cmd_fail`. If it reported nothing: `<command>: failed (CODE_...). See the log for details.` |

So a command that forgets to report a failure still tells the user something, but a
command should report its own failures: only it knows what the user can do about them.

## Help

Help is built from the `cli_cmd_info_t` that the command registers. There is nothing
else to write.

- `help` lists the registered commands with their `description`, sorted by name.
- `help <command>` and `<command> --help` print `usage`, then `help` (or `description`
  if there is no `help`), then the arguments and options from `args`: names, the values
  an option takes (`valid_values`), `description` and `default_value`.

```
$ help mount
Usage: mount [--fs TYPE] [-d DEVICE] -p PARTITION
Mounts the file system on a partition, so that commands like cat and echo can use it. ...

Options:
      --fs <lfs|fatfs>    File system type (default: lfs)
  -d, --device <value>    Storage device index (default: 0)
  -p, --partition <value> Partition index
  -h, --help              Show this help
```

The `help` command itself is registered by the cli (`__cli_init`), so every cli has it.
From code: `cli_print_cmds`, `cli_cmd_print_help`, `cli_cmd_print_usage`.

What to fill in so the help reads well:

- `description`: one short line without a full stop. It is the line in the `help` list.
- `usage`: the command line with placeholders in capitals, optional parts in brackets.
- `help`: one or two sentences on what the command does and what it needs.
- For each arg a `description`. Give `valid_values` only when the values really are a
  fixed list, because they are printed as `<a|b>`.

## A command, start to finish

```c
typedef struct {
    cli_cmd_t *cmd;      // keep it: output and failures go through it
    char *path;
} fs_cmd_cat_t;

// 1. read the arguments into the struct
static code_t __fs_cat_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_cat_t *self = (fs_cmd_cat_t *)impl;
    self->cmd = cmd;
    try_fail(cli_cmd_get_str_req(cmd, "file", NULL, &self->path));
    return CODE_SUCCESS;
}

// 2. do the work
static code_t __fs_cat_cmd_invoke(impl_t impl) {
    fs_cmd_cat_t *self = (fs_cmd_cat_t *)impl;
    ...
    cli_cmd_print(self->cmd, "%s", buf);
    return CODE_SUCCESS;
}

// 3. describe it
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

// 4. register it from a startup task
cli_cmd_register(&fs_cat_cmd_info);
```

Arguments:

| Macro | Kind | On the command line |
| --- | --- | --- |
| `CLI_ARG_POS("file", ...)` | Required positional | `cat /a.txt` |
| `CLI_ARG2("text", false, CLI_ARG_FLAG_POSITIONAL \| CLI_ARG_FLAG_SINGLE_VALUE, ...)` | Optional positional | `help`, `help mount` |
| `CLI_ARG1("--partition", true, .short_name = "-p", .datatype = DATATYPE_INT16, ...)` | Option with a value, required | `-p 1`, `--partition 1` |
| `CLI_ARG("--fs", CLI_ARG_DEFAULT("lfs"), ...)` | Option with a value, optional | `--fs lfs` |
| `CLI_ARG_FLAG("--force", .short_name = "-f", ...)` | Flag | `--force`, `-f` |

- Positional values are matched to the positional args in the order both are written.
- A word in double quotes can hold spaces: `echo "hello world" > /a.txt`.
- A line ends with a line feed (`\n`) in tsh.
- A required arg that has a `default_value` may be left out. `cli_cmd_get_str_req`
  returns the default then. The number and bool getters take their default as a
  parameter and do not look at `default_value`.

## Known gaps

- `valid_values` are shown in the help but not enforced.
- `-h` is taken by help for every command.
- No prompt, no echo of what is typed, no history. tsh has no redirection or pipes:
  `>` and `>>` are arguments of `echo`.
- `echo one two` is refused: text with spaces needs quotes, because a positional arg
  takes one word.
