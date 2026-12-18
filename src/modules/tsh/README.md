# tsh

The shell of tyos: a terminal on a stream (UART1 on the rp2 today, see
[module.h](inc/t3/modules/tsh/module.h)) with commands in the style of unix ones.

- How the terminal works (echo, prompt, line editing) and how to write a command:
  [docs/cli-commands.md](../../../docs/cli-commands.md).
- What is open: [TODO.md](../../../TODO.md) §15a.

## Commands

`help` lists them, `help <command>` or `<command> --help` explains one.

| Command | What it does |
| --- | --- |
| `lsblk` | List storage devices and partitions |
| `format -p N [--force]` | Create a littlefs on partition N |
| `mount -p N`, `umount` | Mount and unmount it |
| `pwd`, `cd [DIR]` | Show and change the working directory |
| `ls [-l] [-a] [PATH]` | List a directory |
| `mkdir [-p] DIR`, `rmdir DIR` | Create and remove a directory |
| `echo TEXT [> FILE \| >> FILE]`, `cat FILE` | Write and print a file |
| `rm FILE` | Remove a file |
| `blktest --force` | Destructive self test of raw storage |
| `lsmod` | List the modules of the firmware, whether they run and their memory |
| `free` | Show how much memory is allocated |
| `NAME [ARGS...] [&]` | Start the module NAME, in the background with `&` |
| `A \| B \| C` | Join modules with pipes. A may be a command of the shell |
| `run NAME [&]`, `kill NAME` | Start a module (also when a command has that name), end a running one |

## Modules as programs

First step of [docs/runtime-modules.md](../../../docs/runtime-modules.md): a module of
the firmware can be started and ended while the system runs.

```text
> lsmod
NAME             STATE     PROC  LAST EXIT
tsh              running   1     -
hello            stopped   -     -
> run hello
>
[hello exited: CODE_SUCCESS]
```

- A module is started by typing its name, like a command: `hello 5`. Commands of the
  shell are looked up first, then modules. The words after the name are its arguments
  (`proc_arg(self->proc, 1, NULL)`).
- `A | B` joins the output of A to the input of B, up to four parts. `|` needs a space
  on each side. The first part may be a command of the shell: it runs to its end at
  once, so its output has to fit in the pipe (`TSH_PIPE_SIZE`). The same module can't be
  in a line twice yet.
- A line is one job ([sys/job.c](sys/job.c)). In the foreground the job has the
  terminal until all its parts have ended, and Ctrl-C asks all of them to end.
- `run NAME` puts the module in the foreground. It has the terminal until it ends: what
  it writes to its `out` stream appears there, what is typed is its `in` stream, and
  Ctrl-C asks it to end. Then the prompt comes back. Nothing is said when it ended with
  `CODE_SUCCESS`, otherwise `NAME: exited with CODE_...`.
- `run NAME &` puts it in the background: the prompt is back at once, the module has no
  input, its output still goes to the terminal, and its end is reported when it happens
  (`cli_notify`, which gives back the prompt and what was typed).
- The exit code of the last one is kept in the session (`last_exit_code`).
- How it is wired: the job of the session has a pipe (`job.in`). It becomes the `in` of
  the first part, and the cli reader is told to write what is typed into it
  (`cli_reader_redirect_input`). When the process ends, the reader takes the terminal
  back (`cli_reader_release_input`).
- `kill` asks a module to end. Its stop and dispose handlers run first. A shell can't
  kill itself.
- A module is in the list when it was registered with `module_register`. One that sets
  `manual_start` does not run at boot.
- Memory: `lsmod` shows in MEM the bytes that were allocated while a module ran and are
  still allocated. When a module ends, what it took with `proc_alloc` is freed, and MEM
  shows what else was left behind. `free` shows the whole heap. The demo module `leak`
  takes memory both ways, try `leak &`, `lsmod`, `kill leak`, `lsmod`.
- [progs/demo.c](progs/demo.c) has five modules to try this with: `hello [N]` writes N
  lines (3 without N) and ends itself, `crash` fails in its update, `idle` runs until it
  is killed or gets Ctrl-C, `shout` writes back what it reads in capitals until a line
  with `q` or the end of its input, `count` reads to the end of its input and writes how
  many lines and bytes it was. They
  show how a module keeps its state in its instance (`self->impl`), writes with
  `proc_println(self->proc, ...)` and reads with `proc_read`.

## Sessions

Commands are stateless: one is created for a line, runs and is gone. What has to survive
from one command to the next belongs to a **session**, `tsh_session_t` in
[core.h](inc/t3/modules/tsh/core.h). A session is one conversation with tsh: its cli (the
terminal on some stream) and the state of whoever types there. Today it holds:

- `cli`: the terminal, with echo and prompt settings.
- `cwd`: the working directory, an absolute normalized path (`/` or `/a/b`).
- `prompt`: the prompt text, rebuilt when the working directory or the mount changes
  (`/a/b> ` while a file system is mounted, `> ` otherwise).
- `state`: a table of named values (holds the lfs config for now).

There is one session, `sh_local`. The rules that keep more than one possible later:

- **A command gets its session with `tsh_session_of(cmd)`**, never through the global.
  The session is found from the cli the command was typed on.
- **The working directory is only a path in the session.** It is not held open, and the
  file system knows nothing about it: every path given to the fs api is absolute.
  `tsh_resolve_path` turns what was typed into that (`../b/./f.txt` in `/a/b` becomes
  `/a/b/f.txt`). A command that takes a path calls `fs_cmd_resolve`, which does this and
  finds the mounted file system. Messages show the path as it was typed.
- `cd` checks once that the target is a directory. `rmdir` refuses the working directory
  and the ones above it, so the session can't be left in a directory that is gone.
- A mount or unmount puts the session back at `/` (`fs_cmd_mount_changed`).

This follows how unix does it: the working directory belongs to the process (there: the
shell), the kernel resolves relative paths against it, and `cd` is a shell builtin
because it has to change the shell's own state. A file system never has a "current
directory" of its own. `fs_t` still has a `cwd` field from before, it is unused.

Planned, not there yet (the session is where each of these goes):

- More than one session: one per stream (second UART, usb, network), each with its own
  cli and working directory. The registry of commands stays global.
- A user and permissions per session, and a login step that creates the session.
- Environment variables (`state` is the start of that), the result of the last command,
  history.
- Mount points, so that a path says which file system it is on. Today there is one
  mounted file system and its root is `/`.
