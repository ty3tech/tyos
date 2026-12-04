# Result codes (`code_t`)

> Written 2026-12-04, when the codes got names. A stub: it covers where the codes are
> defined, how to add one, and what the `try` macros do with them. The values were
> checked to be the same as before the change, and the names and the trace were seen in
> the log of a Pico 2.

Most functions return a `code_t`. Negative values are failures, 0 is `CODE_SUCCESS`,
and positive values are results that are not failures (`CODE_NO_CHANGE`,
`CODE_IN_PROGRESS` and so on). Test them with `IS_FAILURE(code)` and `IS_SUCCESS(code)`.

## Where they are defined

In [src/common/inc/types.h](../src/common/inc/types.h), as two lists and not as a plain
enum:

```c
#define CODE_FAILURE_LIST(X) \
    X(CODE_PANIC)            \
    X(CODE_NULL_REF)         \
    ...

#define CODE_NON_FAILURE_LIST(X) \
    X(CODE_PARTIAL_SUCCESS)      \
    ...
```

This is the X-macro pattern. A list is a macro that calls `X` once per entry, and
whoever uses the list decides what `X` does. Two things use these lists:

- the `code_t` enum, where `X(name)` becomes `name,`
- `code_to_string` in [src/os/core/core.c](../src/os/core/core.c), where `X(name)`
  becomes `case name: return "name";`

So a code and its name come from the same line and can't get out of step.

## Adding a code

Add one `X(CODE_...)` line to the right list. Nothing else changes.

- Comments inside a list have to be `/* */`. A `//` comment swallows the line
  continuation and breaks the macro.
- A code's value is its position in the list. Adding one in the middle renumbers the
  ones after it, which is fine inside one build. Don't store the numbers anywhere that
  outlives a build (a file, a protocol).
- Failure codes count up from -100 towards `CODE_ERROR` at -1. A `_Static_assert` below
  the enum stops the build when the list gets too long for that; lower
  `__CODE_ERROR_END` then.

## Names

`code_to_string(code)` returns the name as written in the source (`"CODE_TIMEOUT"`), or
`"?"` for a value that is not a code. The error block that the `try` macros print uses
it: `CODE_NOT_CONNECTED (-28) in ...`.

The names take about 2 KB of flash. Define `CFG_CORE_CODE_NAMES=0` to leave them out;
every code then prints as `"?"`.

Native (SDK) error codes still print as `?`: `hal_code_to_string` has no port
implementation yet.

## The trace of an error

A failure is usually passed on by every function between where it happened and where
it is dealt with, each one with `try_fail(...)`. The first report gets the full error
block. Each function further up that passes the same error on adds one line:

```
[ERROR]: CODE_TIMEOUT (-82) in __tt_mid
    expression: __tt_inner()
    file: .../display_test.c:171
    native_code=-1 (?), returns to 0x10002959
[ERROR]:   at __tt_outer (.../display_test.c:172)
[ERROR]:   at __tt_run (.../display_test.c:173)
```

There is no banner around the report. The trace lines come after it and nothing can
tell which one is the last, so an "END" could only ever be in the wrong place. A panic
still gets the `BEGIN`/`END handle_error_code` banner: nothing follows it. `returns to`
is where the function that reported the error returns to, which is one more caller for
`addr2line` when that caller doesn't use the `try` macros.

Read it like a stack trace, innermost first. It only shows functions that pass the
error on through a `try` macro: a function that returns the code by hand is missing
from it.

Nothing links two reports, so `handle_error_code` (src/os/core/core.c) decides that a
failure is "the same error, one level up" when it has the same code, comes from a
shallower stack than the last report, and no `try` has succeeded further up the stack
in between. An error that simply happens again (a loop that fails on every pass) comes
from the same depth, so it gets a full block each time. A wrong guess only changes how
much is printed, never the code that is returned. The rule and its limits are in the
comment above `handle_error_code`.

- `CFG_CORE_ERROR_TRACE=0` turns it off: every level prints a full block, as before.
- The state is one per system. An error in an interrupt in the middle of a trace starts
  a new block.
- A panic always prints the full block.

Checked on a Pico 2 on 2026-12-04 with a three-level chain run twice, with a successful
`try` in the cleanup of the middle level: one block and two lines, both times.

A real unwind (every frame, as addresses to resolve on the host) is a possible later
addition: see TODO.md §3.

## The `try` macros log

`try()`, `try_fail()` and `if_not_try()` (in
[src/common/inc/t3_common.h](../src/common/inc/t3_common.h)) print an error report
for every failure code before the caller gets to look at it. Don't wrap a call in them
when one of its failure codes is an expected answer, such as `CODE_NOT_CONNECTED` from
a display that is unplugged. Take the result into a variable and test it instead.
