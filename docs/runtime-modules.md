# Runtime modules and processes (plan)

**Status: a plan. None of this exists yet.** Written on 2026-12-18 from a design
conversation. It gives the work on storage, file systems and tsh a goal to aim at. The
steps are in [TODO.md](../TODO.md) §16.

## The goal

Today a module is compiled into the firmware, loaded once at startup, and decides what
the device does. Without modules the system sits in its loop.

The goal is an ecosystem of modules that works like executables on a unix system:

- Some modules are compiled into the build, as now. Others are **files on storage**,
  loaded and started while the system runs.
- A PATH-like variable says where to look for them (`/bin`, ...).
- A module is started from tsh by name, or from code.
- A running module has an **exit code** and **standard streams**, so modules can be
  chained and piped.
- Short programs (`ls`-like) and long-running services use the same mechanism.

## Decisions so far

| Topic | Decision |
| --- | --- |
| Portability of a binary | One binary per CPU architecture for v1. Run-anywhere (a VM) is a later idea, see "Later". |
| Where loaded code runs | In RAM for v1. The format and the loader are written so that running from storage is a second way to place the code, not a new format. |
| Short-lived against service | One mechanism. A service is a process that does not exit. |
| Programming model for v1 | Update-style only: a program does a step in `update` and returns. Blocking programs come after context switching works. |
| Compiled-in modules | Started by name the same way as files in `/bin`. One registry, where the code lives is a detail. |
| Instances | A module can run more than once at a time, unless it declares itself a singleton. |

## Two words: module and process

The line between them is fuzzy in the code today. The plan fixes it like this:

- A **module** is the program: its code and its description. Compiled in, or a file.
- A **process** is one running instance of a module. It owns the state, the resources,
  the three streams, the working directory and environment it was started with, and the
  exit code.

"Start a module" means "create a process from it". The modules of today are the ones
started automatically at boot.

`proc_t` already has much of the shape: `init`/`start`/`update`/`dispose` handlers, a run
mode and `proc_exit(self, exit_code)`. What it does not have is in "Gaps".

## The binary

### What it depends on

- **The CPU architecture** (instruction set and calling convention). RP2040 is
  Cortex-M0+, RP2350 is Cortex-M33 or RISC-V, ESP32 is Xtensa, ESP32-C3/C6 are RISC-V.
  An M0+ binary runs on an M33, nothing else crosses over. Not the board.
- **The version of the tyos interface** it was built against.
- **Today also the build configuration of the firmware**: many structs change their
  layout with `OS_CAPS` (`cli_writer_t` gets a member with markdown on). A module built
  against one configuration reads those structs wrongly on another. This is why the
  interface below must not expose internal structs.

### How calls into tyos resolve

Chosen for v1: a **function table**. The kernel passes a versioned table of function
pointers to the entry point of the module, and the module calls through it. It is the
pattern tyos already uses (`mem->alloc`, `stream->write`, the impl structs). Rules:

- The table only grows. Entries are never removed or reordered.
- Modules see opaque handles and functions, not the structs behind them.
- The header of the binary names the table version it needs.

Considered and not chosen for now:

- Linking the module against the addresses of one `tyos.elf`: simple, but the module
  then only works with that exact firmware build.
- Linking by name at load time (the module lists imported names, the loader looks them
  up in an export table): the most flexible, needs a symbol table in flash and a full
  loader. Can be added later without changing the modules' source.

### The file format

A header, then code, data and a relocation table. Not "entry point at offset 0": with a
header the loader can refuse a wrong file with a clear message.

Header fields: magic number, format version, architecture, interface version, entry
offset, sizes of code, data and bss, relocation table, required caps, flags (singleton,
start at boot), name, checksum.

A host tool in `tools/` builds the file from the linked ELF. The file keeps code and data
as separate sections and keeps its relocations, which is what leaves running from storage
open.

### Where the code runs

- A file in littlefs can't be run in place: its blocks are scattered and not at a known
  address.
- **v1: load into RAM.** The loader allocates a block, copies code and data, and patches
  addresses from the relocation table. Code in RAM also keeps running while flash is
  written.
- **Later: run from storage**, for modules too big for RAM. The code is installed into a
  contiguous raw region and relocated once at install time. Needs an allocator for flash
  regions. The loader interface speaks of "place the code, place the data", so this is
  another implementation of the same step.
- Ports differ: the ESP32 can only execute from certain memory regions, AVR can't
  execute from RAM at all.

## Processes

### Standard streams, exit codes, environment

- Every process has three streams: in, out, error. Started from tsh they are the streams
  of the session's cli. A pipe is a ring-buffer stream between two processes.
- The exit code is a `code_t`. Negative is a failure. The session keeps the last one,
  which gives `&&` and `$?`.
- Working directory, PATH and variables are copied from the session into the process
  when it starts. They live in `tsh_session_t` for that reason, see
  [the tsh README](../src/modules/tsh/README.md).

### Short programs and services

No separate types. A program exits from its update loop by reporting that it is done. A
service never exits and does not read its input stream, so it is not useful in a pipe by
convention, not by rule. Services are talked to through messages. The header can carry a
"start at boot" flag.

### tsh

- Some commands must run inside the shell because they change the session (`cd`). All
  tsh commands of today are builtins in that sense. Lookup order: builtins, then PATH.
- While a foreground process runs, tsh passes what is typed to its input stream and
  stays responsive. This is also where Ctrl-C gets to stop a running command.
- Background processes (`&`) come with that.

## What is built

Kept up to date as the steps of TODO §16 land. Everything else in this document is plan.

**Module registry that stays, and the life of a module at run time (2026-12-18).**
Checked on the Pico 2 with tsh, see [the tsh README](../src/modules/tsh/README.md).

- The registry (`module_register`) is kept after startup. An entry has a `name` and a
  `manual_start` flag: without the flag the module is loaded and started at boot as
  before, with it the module is only registered.
- `module_find(name)`, `module_registered_count()`, `module_get_reg(i)` look modules up.
- `module_launch(module)` loads and initializes a registered module and hands its
  process to the scheduler, which starts it on the next frame. A module that has ended
  can be launched again. It gets a new process id each time.
- A module ends in one of three ways, and all three take the same path:
  it calls `module_exit(self, code)` on itself when it is done; its `update` returns a
  failure, and the scheduler ends it with that code (a process `error_handler` can say
  carry on); something else calls `module_exit` on it.
- The path: `proc_request_exit` marks the process, the scheduler of its core runs the
  `stop` handler on its next pass, exits the process, emits `proc->on_exit` (the code is
  in `proc->retval`), runs `dispose`, and takes the process off its list at the end of
  the frame. Nothing ends in the middle of its own update.
- tsh: `lsmod`, `run NAME`, `kill NAME`. `run` returns at once and the session is told
  when the module ends.

**Standard streams, foreground and background (2026-12-18).** Checked on the Pico 2
with the demo modules of tsh.

- A process has `in`, `out` and `err` (`proc_t`), each a `stream_t *` or NULL. It gets
  the ones of the process that creates it, unless its config or its creator sets others.
  The streams belong to whoever set them.
- `proc_println`, `proc_print`, `proc_eprintln` write to them, `proc_read` reads what is
  waiting on `in` without waiting for more, `proc_in_ended` tells "nothing yet" from
  "over". The log is separate and stays global.
- A pipe (`pipe_stream_t`, [pipe.h](../src/os/core/inc/t3/core/pipe.h)): a stream that
  one side writes and the other reads, with a fixed buffer. Nothing waits: a read
  returns what is there, a write that does not fit as a whole writes nothing and returns
  `CODE_INSUFFICIENT_SPACE` (not a failure, try again next update).
- Streams can end: `stream_close` says nothing more will be written, and once the rest
  has been read `stream_is_ended` is true. Only the pipe implements it so far.
- tsh: `run NAME` puts the module in the foreground. Its `out` is the terminal, its `in`
  is a pipe that the cli reader fills with what is typed, Ctrl-C asks it to end, and the
  prompt comes back when it has ended. `run NAME &` runs it in the background with no
  input.

**Arguments, modules by name, and pipes (2026-12-18).** Checked on the Pico 2 with the
demo modules of tsh: `hello 2`, a bad argument, `hello 2 | shout | count`,
`echo "x" | count`, `cat c.txt | shout | count`, typed input through `shout | count`,
Ctrl-C on a pipe, a reader that ends first (`hello 5 | crash`), a pipe in the
background, and a command whose output is too big for the pipe (`help | count`).

- A process has `argc` and `argv` (`proc_set_args`, `proc_arg`), copied for it and
  freed when it ends. `argv[0]` is its name. A module can read them from `init` on.
- `module_launch(module, opts)` takes the arguments and the three streams
  (`module_launch_t`).
- tsh starts a module when its name is typed: `hello 5`, `hello &`. Commands of the
  shell are looked up first, then modules. This is where a search path for programs on
  storage goes later.
- Pipes: `hello | shout | count`. Each part gets a pipe as its `out` and the next part
  gets it as its `in`. When a part ends its `out` pipe is closed, so the next part reads
  the rest and then the end of its input. Its `in` pipe is closed for writing
  (`pipe_stream_close_read`), so the part before it gets a failed write and ends.
- The first part of a pipe may be a command of the shell (`ls | shout`). It runs to its
  end at once with the pipe in the place of the terminal, so its whole output has to fit
  in the pipe (512 bytes). What does not fit is counted and reported.
- The cli has a `dispatch` hook that gets every line before the commands do, and
  `cli_exec_msg` to run a line that is already split into words. tsh uses both.

**Memory of a process: accounted, and its own memory freed on exit (2026-12-18).**
Checked on the Pico 2 with tsh. Needs `TRACK_ALLOCS`, which is on now.

- The tracking allocator (`alloc_os`) is the default again. Every allocation has a
  header and an entry in a table, and now also an **owner**: the process that was
  running when it was made (NULL for the system: before the scheduler runs, and in an
  interrupt). The sys layer tells the allocator who is running through
  `mem_set_owner_provider`, so core does not have to know what a process is.
- `proc_alloc(proc, size)` is memory a process asks for itself. It is freed when the
  process ends. A module that only uses this can't leak.
- Everything else that was allocated while a process ran is only **counted** when it
  ends, logged, shown by `lsmod`, and handed to the system. It is not freed: it may be
  something the framework keeps on purpose (the `proc_t` of a module the shell started,
  a mounted file system, a pool that grew).
- tsh: `free` shows the heap in use, `lsmod` has a MEM column. The demo module `leak`
  takes memory both ways: after `kill leak` its own 64-byte blocks are gone and its
  100-byte blocks are reported as left behind.
- What the numbers said on the first run: `hello | shout | count`, `ls` and `cat` run
  twice left the heap at the same size, so nothing leaks on those paths.

Not there yet: a second instance of the same module (`shout | shout`), arguments
declared like command arguments, resources of a process (open files, claims,
subscriptions) released on exit, loading from storage.

## Survey: processes and the scheduler today

Read on 2026-12-18: `sys/proc.c`, `scheduler.c`, `context.c`, `thread.c`, `kernel.c`,
`modules.c`, `hal/cpu.h`, and `proc.c`, `thread.c`, `cpu.c` of the rp2 port. Read only,
nothing was run for it.

### What runs

- The kernel starts one scheduler per core. Each one loops over `sys_scheduler_update`
  on the stack of its core.
- One pass (a frame): tasks, timed functions, queued events, then **every process in the
  core's list gets one `proc_update` call**, in list order.
- A module becomes a process in `module_init`: one `proc_t` per module, with handlers
  that forward to `module_start`, `module_update`, `module_dispose`. With the scheduler
  on, the scheduler starts the processes (first pass: `proc_start`, later: update).

So processes are cooperative, round-robin, and share one stack per core. This is the
update-style model of v1 and it works today.

### What a process owns

`proc_t` has: name, id, core, priority, the handlers (`init`, `start`, `update`, `stop`,
`dispose`, `error`), a status, `retval`, time counters, a `cpu_credit`, and two pointers
(`state`, `impl`).

It does not have: a stack, saved registers, a memory region, a list of what it holds
(files, claims, subscriptions), streams, arguments, a working directory, a parent, or
anyone waiting for its exit code.

### What is there in name only

| Thing | State |
| --- | --- |
| `context_store`, `context_resume` | Empty, return `CODE_UNHANDLED`. `hal_context_store/resume` are declared and not implemented anywhere. |
| `ports/rp2/src/proc.c` | Empty. |
| `ports/rp2/src/thread.c` | The FreeRTOS-derived PendSV switch for the M0+ (see TODO §4). Only compiled with `SYS_THREAD`, which is off. It switches `current_thread`, not a process. `port_switch_context` clears the PendSV pending bit where a switch has to set it. |
| The systick handler | Registered by each scheduler, the body does nothing. |
| `yield()` | Marks the process as yielding and calls the empty `context_store`. It returns to the caller: nothing else runs. |
| `proc_sleep` | Sleeps the whole core. |
| Priority and `cpu_credit` | Kept and updated, not used to choose what runs next (only in the order of tasks). |
| `PROC_RUN_MODE_SYNCHRONOUS` | A process with a `start` and no `update`: start runs once and the process is terminated. |
| `SYS_IPC` (`ipc_stream` in `proc_t`) | A field behind a cap, nothing uses it. |

### Things that will get in the way

1. **Module handlers took no argument** (`code_t (*update)()`). A module could only find
   its state in global variables, so it was a singleton by construction. **Changed on
   2026-12-18:** every handler gets `module_t *self`, and a module keeps its state in
   the struct behind `self->impl`. A module object is still one static instance. Making
   a second one at run time is the next part.
2. **The module registry was freed after startup.** Changed: it stays, see "What is
   built".
3. **Two state machines** for one thing: `module_state_t` and `proc_status_t` overlap
   (idle, running, paused, stopped) and are updated separately.
4. **A failing update was ignored under the scheduler.** Changed: it ends the process
   with that code, unless the process has an error handler that returns `CODE_SUCCESS`.
5. **There was no "I am done".** Changed: `proc_request_exit` / `module_exit`, and the
   `on_exit` event of the process. Before, a stop request was never acted on under the
   scheduler: a process in `STOP_REQUESTED` was skipped forever.
6. **`proc_stop_wait` waits in a loop** for the process to stop. Called on the core the
   process runs on, the process never gets to run and the wait times out.
7. **`mem` is one global pointer** for both cores. Switching it per process to get a
   heap per process is not safe while the other core runs another process. The current
   allocator has to be found per core or through the current process.
8. `__module_proc_init` calls `module_update`. It looks like it should not. No effect
   today as far as read: check before relying on `proc_init` handlers.
9. `PROC_CURRENT` is set by the scheduler before each update, so "the current process"
   is known in task context. In an interrupt it is whatever was running.

### What this means for the plan

- **v1 needs no context switch.** Start by name, exit code, streams, pipes and cleanup
  can all be built on the update loop that exists.
- The work is in the process and module structures, not in the port: instances
  (point 1), a registry that stays (2), one state machine (3), an end-of-process path
  with an exit code somebody receives (4, 5), and ownership of memory and resources.
- **The context switch is its own project** and nothing above waits for it. It needs:
  a stack per process, the switch itself per architecture (ARMv6-M and ARMv8-M with FPU
  for the rp2 chips, in the arch layer of TODO §3), a tick that asks for a switch, and
  a decision whether a thread or a process is the thing that owns a stack. It is what
  later gives blocking programs, time limits and, with the MPU, memory bounds.

## Gaps

None of these looks like a deal-breaker. Roughly in the order they block things:

1. **Getting a binary onto the device.** There is no file transfer. Needed before
   anything can be tested: a transfer protocol over the terminal, or a host tool that
   builds a littlefs image.
2. **Processes have no stack of their own and no context switch** (TODO §4). The system
   can't interrupt or limit a process, a process has no memory bounds, and there are no
   threads. v1 works without it (update-style), blocking programs do not. See the
   survey above.
3. **Module state is static.** A module is a global object with global variables (the
   `tsh` object, for example). State and config have to move into the instance before a
   module can run twice.
4. **Cleanup on exit.** A program that leaks on every run is not acceptable. A heap
   region per loaded process would make cleanup one free (`mem` is pluggable). Open
   files, claimed pins and subscriptions need tracking per process.
5. **End of stream.** A reader on a pipe has to learn that the writer is gone. Done for
   the pipe: `stream_close`, `stream_is_ended`.
6. **Back-pressure.** A write to a full pipe has to say "try again", not block or drop.
   Done for the pipe as all-or-nothing writes. A partly written count needs `write` to
   return a length, see TODO §16.
7. **A stable interface.** Decide what goes into the function table, and hide the
   config-dependent structs behind it.
8. **Startup hooks.** `STARTUP_TASK` relies on linker sections collected at build time.
   The loader has to run them for a loaded module.
9. **No memory protection.** A faulty module takes the system down. The MPU of the M33
   could help later, and would change how calls into tyos are made.
10. **Trust.** Whoever can write to the file system can run code. Signing is for later.

## Memory: who owns it, and what keeps processes apart

Thought through on 2026-12-18, nothing of it is built. Two questions that are easy to
mix up.

### Who owns an allocation (needed for cleanup on exit)

Every allocation in tyos goes through the `mem` allocator table, so the framework can
be in control. A loaded program has no other way to get memory at all: it only has the
function table. Two ways to know what belongs to a process:

| | Tag and track | A region per process |
| --- | --- | --- |
| How | One heap. Each allocation records the process that made it. On exit everything with that tag is freed. | The process gets one block at launch and an allocator that works inside it. On exit the block is freed. |
| Needs | The tracking allocator that exists (`alloc_os`), plus an owner per allocation. | An allocator that can run on a given block. The C library's can't. TLSF is the usual choice on microcontrollers. |
| Gives | Cleanup, a leak report per process, a quota by counting. | Cleanup in one step, a hard limit, no fragmentation of the system heap, and a contiguous block, which memory protection needs. |
| Costs | A header per allocation and a walk at exit. No isolation. | The size has to be chosen at launch. |

Plan: tag and track first, for compiled-in modules. A region per process for loaded
programs, where the loader takes one block for code, data and heap anyway. **Tag and
track is built, see "What is built".**

The hard part is not the allocator, it is **memory the framework allocates while it
works for a process** (a file descriptor, a subscription, a pool that grows). On unix
the system call boundary settles it: the kernel allocates from its own heap. tyos has no
boundary, it is one call stack. So:

- What a process allocates for itself is charged to the process.
- What the framework holds for a process is not memory of the process. It is a
  **resource** with a way to release it (close the file, unsubscribe, release the
  claim), kept in a list on the process and released on exit before the memory goes.
- For loaded programs the function table is a natural boundary: a call through it
  switches to the system allocator and back.
- An allocation in an interrupt belongs to the system, whatever process was interrupted.
- `mem` is one global pointer for both cores today. The current allocator has to be
  found per core, through the current process.

### What keeps one process out of another's memory

Today: nothing, and nothing can without hardware. There is no MMU on these chips. What
there is:

- **The MPU** (RP2040 and RP2350 have one): a few regions with access rights, set again
  on every context switch so that a process only reaches its own code, data and stack.
  A stray access faults, and the kernel ends that process and carries on.
- It needs, in this order: context switching with a stack per process; a contiguous
  region per process; process code running unprivileged; and then **calls into the
  kernel can't be plain function calls any more**, because kernel memory is out of
  reach: they go through a trap (SVC). Peripherals are out of reach too, so drivers
  stay on the kernel side.
- Cheaper steps that catch mistakes without stopping an attacker: a stack limit
  register per process (PSPLIM on the M33) to catch stack overflow, and guard words
  around regions that are checked on free and on exit.
- Ports differ. The ESP32 has its own mechanisms. No promise that every port can do it.

So memory protection comes after context switching and with the trap interface, and the
choice of a region per process for loaded programs is what keeps it possible.

## A hosted port (tyos as a linux program)

Wanted sooner than later, for testing without hardware. Judged realistic for the basic
system: the main loop, logging, the cli, time, memory, streams, the scheduler, and
storage and file systems on top of a file. Each of these needs only a small piece of the
hal:

| Part | On linux |
| --- | --- |
| Log and cli streams (uart) | stdin/stdout, or a pseudo terminal so that minicom can connect |
| Time and ticks | `clock_gettime` |
| Memory | `malloc`, or the tyos allocator on one big block |
| Storage | A file used as the flash, with the same erase and program rules enforced, so bugs show up there too |
| Interrupts | Signals or a thread, the hard part to get faithful |
| Second core | A thread |

Not expected to come cheap: displays and GUI, DMA, pins, and anything timing-exact. Those
can stay unsupported caps on that port.

It is also the first step toward the same module **source** running on a desktop. The
same **binary** running everywhere needs a VM.

Before starting: generic code must not include vendor or rp2 headers (TODO §2 and §3),
or the hosted port will not compile.

## Built on top of this

Ideas added on 2026-12-18. They come after the base above works, and are written down now
so that the base leaves room for them.

### Getting modules onto a device

- **At build time:** compiled into the firmware as now, or built as files and placed into
  a file system image that is flashed along with the firmware.
- **At run time:** uploaded through tsh, installed from a URL, or by a package manager.

What this asks of the base:

- The header needs a name and a version next to the interface version and the
  architecture, so that an installer can tell what fits a device.
- An install must not leave half a file behind: write to a temporary name, check the
  checksum, then rename (a rename is atomic in littlefs).
- The host tool that builds a file system image is the same one that closes gap 1.
- Installing from a URL needs the network stack. Signing matters more once code arrives
  over a network.

### Switching modules on and off: device states

Long-running modules are started and stopped at run time by triggers (a sensor, an
interrupt, a timer), to change what the device does. Example: a motion sensor starts the
"active" module, which turns on lights. When the motion ends, that module is stopped and
the "idle" module is started, which turns the lights back and lowers a thermostat. A
device state is one module.

This is a **supervisor**: something that knows which modules belong to which state and
reacts to triggers. On other systems it is the job of init or systemd. What it asks:

- **Cleanup on exit becomes central** (gap 4). The module that starts next needs the
  pins and buses the stopped one held.
- A trigger from an interrupt only posts an event. The start and stop happen in task
  context.
- Loading and relocating on every switch costs time. A module should be able to stay
  loaded while stopped: loaded, stopped and running are three states.
- Triggers need debouncing or hysteresis, or a flickering sensor restarts modules in a
  loop.
- State that has to survive a switch can't live in the module. It needs a home outside
  (properties, messages, a file).
- **Decided:** start with exclusive states, one active at a time, which also gives the
  guarantee that two states can't coexist. Keep the design open for a state made of
  several modules, and for modules switched independently.
- **Open: where the rules live.** Candidates: an initial module sets up the triggers and
  hands over to the current state; units in the style of systemd, each naming its
  triggers, loaded at startup; one state chosen as the first (the idle one), which
  registers events and triggers and then asks for the state to be assessed again. Or
  tsh scripts hooked to events. The rules should end up as data, not code.

### Arguments

A module is started with arguments, from tsh or from code, the way commands are now.
`cli_cmd_info_t` already describes arguments and gives help for free: a module should
declare its arguments the same way. If that description sits in a section the loader can
read without starting the module, `help` works for files in `/bin` too.

### tsh scripts

tsh text stored in a file and run like a shell script. tsh has to grow from a command
runner into an interpreter:

- A subset of POSIX sh, not a new language: variables, quoting, comments, `;`, `&&`,
  `||`, `|`, `>`, `>>`, `<`, `$?`, `$1`, `if`, `while`, `for`.
- Structure: lexer, parser, executor. A line typed at the prompt and a line of a script
  go through the same three. Redirection moves out of `echo` into the executor.
- A script is an executable like a module (found through PATH, marked by a first line
  or by its header), and runs as a process with its own copy of the session.
- A boot script (`/etc/rc`) can then mount file systems and start services. That covers
  what the fstab idea was for.
- Constraint from the update-style model: the interpreter can't block while a command
  it started is running. It has to be a state machine that waits across updates.

### Devices talking to each other

A tsh session is a cli on a pair of streams, so a session can sit on a link to another
device: a remote shell over any hardware with a stream (UART, SPI, I2C, wifi). A user
connects to one device and from there to the ones around it, like a small local network.
The same links carry other exchanges between devices, to build one product from several
controllers. Example: an audio device with a display and many controls, one controller
for the audio processing, one for display and user interface, exchanging state and
events. Concept work exists in `sys/comm` (typed request and response messages over a
stream pair, with `ping`, `ack`, `error`, `get_props`, `prop_value`, `enum_ctrls`) and
`core/serialization`.

What this asks:

- **Layers.** One link has to carry a terminal, messages and file transfer at once, so
  a raw byte stream is not enough:
  link (a stream) → framing (packets, checksum, channel number) → channels (terminal,
  messages, files).
- **SPI and I2C are not symmetric.** The slave can't send on its own. It needs polling
  by the master or a line to ask for attention.
- **The connecting side** needs a command that passes the local terminal through to the
  remote one, turns local echo off (the remote end echoes), and has an escape key to
  come back.
- **Names and routing.** Devices need ids. **Decided:** point-to-point links with
  forwarding of messages come first, since every protocol can do one-to-one and not
  every one can do one-to-many. A shared bus where every node hears everything is a goal
  for later. The send and receive behaviour is implemented per protocol.
- **Access.** A remote shell is full control of the device. This is where users and
  login for sessions stop being optional.
- **CAN.** CAN itself is a link with small frames (8 bytes, 64 with CAN FD), priority by
  message id, and every node hears everything. It needs a controller and a transceiver
  (the ESP32 has a controller built in, the rp2 chips do not). Suggested: take the model
  (broadcast, publish and subscribe, priority by id) for the message layer, and make CAN
  one transport among the others. Protocols to read before extending `sys/comm`:
  CANopen (its object dictionary is close to the props messages) and Cyphal (publish and
  subscribe, made to run over more than one transport).
- File transfer over a link is the same thing as "upload through tsh" above.

## Later

- Run from storage.
- Blocking programs and threads, after context switching.
- Linking by name.
- Memory protection and signing.
- Package manager, install from a URL.
- The supervisor for device states.
- tsh as an interpreter, scripts, a boot script.
- Links between devices: framing and channels, remote tsh, messages, CAN.
- A bytecode VM (WebAssembly, Lua, MicroPython) as another kind of executable behind the
  same header: one binary for every port, sandboxed, slower.
- The dream: the same binary on anything from an ESP32 to a VM inside linux or bare
  metal on a desktop board.

## Prior art to read

Zephyr LLEXT, the NuttX ELF loader and binfmt, the ESP-IDF ELF loader, uClinux bFLT (a
flat format with relocations, close to what is described here).
