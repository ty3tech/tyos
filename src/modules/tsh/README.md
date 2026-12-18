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
