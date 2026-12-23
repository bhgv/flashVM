# Debug AVM1 in the paired player

[Русский](STYX_RPC_DEBUG.ru.md) · [Paired player](STYX_RPC_PLAYER.md) · [VM debugger API](DEBUG_API.md) · [Playback adapter](../src/styxrpc/playback_debug.c)

The paired player can stop before an AVM1 action in the interpreter or in
native JIT code. The controlling program opens the existing Styx mount,
for example `/flash/.state` in DisVM. `debug` pauses timeline ticks and
installs the handler. The execution engine follows the player's `--jit`
or `--no-jit` setting and the current body's eligibility. Embedders can
supply their own debugger callback.

Open a fresh write fid at offset zero for each command. Finish it with an
optional newline. Write errors indicate that the command was rejected.

| Command | Effect |
| --- | --- |
| `debug` | Pause and install the breakpoint handler in the uploaded movie. |
| `break <offset> [function]` | Set a breakpoint at the decimal byte offset in the named AVM1 function. Omit the function for a top-level block. |
| `clear <offset> [function]` | Remove that breakpoint. |
| `break-line <line> <path-hex>` | Set a breakpoint on a one-based SWD source line. |
| `clear-line <line> <path-hex>` | Clear the same source breakpoint. |
| `start` | Start the paused timeline until it encounters an enabled breakpoint. |
| `continue <stop>` | Continue the current activation from the given stop ID. |
| `step <stop>` | Resume and stop before the next action, including one in a callee. |
| `next <stop>` | Resume and stop in the current frame or its caller. A callee's breakpoint can still stop first. |
| `step-line <stop>` | Resume to the next mapped source line or frame. |
| `finish <stop>` | Resume until the current call returns. If there is no caller, continue. |
| `finish-line <stop>` | Step out to the caller's mapped source. |
| `next-line <stop>` | Resume to the next mapped source line in this frame or a caller. An explicit breakpoint can still stop inside a call. |
| `interrupt` | Request a stop at the next action while the timeline is running. |
| `pause-all` | Request the next checkpoint of the timeline and each currently registered AS worker. |
| `continue-all` | Resume the timeline and workers, cancelling queued pauses. |

Use `symbols-begin <catalog> <total-bytes>` to stage a matching SWF followed
by its SWD. Send contiguous byte fragments with
`symbols-bytes <catalog> <offset> <hex>`, then
`symbols-commit <catalog> <swf-bytes>`. The catalog is the current
`debug.image` value. Commit runs between owner VM calls and adds the source
map by exact SWF content. The map is reused when the target is restarted.

For a fresh movie with actions in its first frame, send `debug`, `break 0`
and `start`. Open a fresh read fid for each snapshot. Wait for
`debug.state=stopped` and obtain `debug.stop`. For the first stop in the
connection send `clear 0` and `step 1`. The next stop has a new ID. Send
`continue` with that ID to let the frame finish. A stale ID fails without
resuming the movie. Break and clear also work while stopped. Function names in
commands are counted byte strings of up to 127 bytes. Line feeds and NUL
are excluded. Same-named functions share their breakpoint table.

At a stop, `state=debug` and the `debug.*` fields give the ID, byte offset,
mapped source and line, and up to four cached innermost frames, each with the
offset, [engine](../include/flashvm/crash.h#L29) and name. Each frame includes up to four raw local values. Source is empty and
the line is zero if no source map is attached. Nonprintable and non-ASCII
bytes in the displayed labels become `?`. Outside a stop, `debug.state=armed`
indicates that the loaded context has the debugger attached.

The stopped snapshot includes bounded `debug.watch=` rows in the form
`parent target type name_hex value_hex`. Roots use `fN` for frame N.
Objects use `oN` scoped to the snapshot. Repeated IDs identify aliases,
including self-references. For an object, the decoded value field may be
`@oN`, `@aN`, `@dN` or `@eN`. The letter distinguishes an object, array,
dictionary or dictionary entry. The decimal serial stays stable within the
owning context across stops and is used only for comparison. Page requests
still use the snapshot-local `oN` from the target column. A dictionary row
has type `dictionary` and points to `entry` rows whose own fields are
`key` and `value`. A dash denotes an absent ID or an empty byte field. Own data properties are copied without evaluating getters or live
bindings. `debug.watch.partial=1` indicates that the capture omitted data.
The [IDE Watch](../../ide/DEBUGGER.md#watch) reads these rows directly.

When `debug.watch.control=1`, write `watch-page TASK STOP OBJECT CURSOR`
using the selected `debug.target` and `debug.stop`. Use the decimal part of
the object ID and cursor zero for the first page. A new read fid returns
the latest matching response in `debug.watch.page=`. That row begins with
`TASK STOP OBJECT CURSOR NEXT EXACT`, a tab, then semicolon-delimited Watch
rows. An empty page can still advance `NEXT`. Zero ends the range. `EXACT=0`
marks omitted or clipped keys or a missing object identity in the page.
Compare the four echoed coordinates before using the response. A competing
query can replace the result. Resume or a selection change invalidates its
coordinates. The stop owner copies up to eight own fields per request.

At an actual breakpoint the timeline's VM call is still on the stack.
The player services `.state` while holding it and refuses unrelated file
I/O, ordinary upload and restart. An attached timeline can stage an FWS/SWD
pair through `reload-begin STOP SIZE`, consecutive
`reload-bytes STOP OFFSET HEX` writes, and `reload-commit STOP`. All commands
require the current stop. The FWS length separates the images and the DebugID
must match. When `debug.project=FVP1`, the same commands also accept a series
beginning with the four ASCII bytes `FVP1`. Each record has two big-endian
32-bit lengths for the path and the FWS/SWD pair, followed by those bytes.
The first record has an empty path and contains the root image. Up to eight
children have distinct canonical absolute VFS paths including their terminating
NUL. The player validates the full series before accepting it. It serves the
child images by their paths for the lifetime of the replacement project.
The owner unwinds the old activation before replacing the image
and incrementing `debug.reload`. Use `debug` to attach to the replacement.
Restore source points before `start`. Send `arm-step` after `debug` to stop at
entry on the next start. Connection loss aborts that execution. This
interface stops timed timeline execution. It does not stop a callback
already running inside an ordinary Styx request. Upload and restart outside
a stop replace the context and its breakpoints. Stop IDs do not repeat on
that connection.

Run the `styxrpc-native-debug-*` tests after configuring libstyxrpc with
the paired player executable and DisVM build. They verify the VM's actual
breakpoint location, single action stepping, stale IDs, I/O restriction
and resumed SWF execution on local sockets and TCP.
[Limbo fixture](../../lib/styxrpc/tests/flashvm/native_debug.b).

## Load source symbols

Start the paired player with `--symbols FILE.swd` alongside its connection
options. The player reads the local file up to 16 MiB and associates it with
each uploaded or startup SWF by exact DebugID. An unreadable sidecar prevents
that session from starting. A mismatched or invalid map leaves the movie
available for bytecode debugging. The `.state` field `debug.symbols` reports
`pending`, `loaded` or `rejected`. Loaded maps advertise
`debug.line.control=1` for the source commands above.

At a mapped stop, `debug.source.hex` and `debug.function.hex` preserve the
whole UTF-8 labels within the bounded snapshot. `debug.line` is one-based.
The [IDE source commands](../../ide/DEBUGGER.md#navigate-actionscript-source)
open the corresponding file from its VFS. [SWD formats](SWD_DEBUGGING.md)

For `break-line` and `clear-line`, encode the full path in lowercase
hexadecimal UTF-8 bytes, up to 256 decoded bytes. For example,
`break-line 12 4d61696e2e6173` sets line 12 of `Main.as`. The player
compares the path with the SWD label using either slash style. It accepts a
unique basename when the author and IDE roots differ. A missing or ambiguous
source, unmapped line or malformed request fails the write. A loaded, paused
movie can accept line breakpoints before its first stop.

Each enabled source breakpoint contributes one `debug.point=LINE UNIQUE PATHHEX`
row even if SWD lists several action offsets. `UNIQUE=1` permits matching a
basename across VFS roots. Each read is a fresh set. If the rows exceed the
status budget, `debug.points.partial=1` marks the omitted coordinates.

## Read source files before the first stop

Open `.debug-sources` on a fresh read-only fid. Its first line is the decimal
image generation also reported by `debug.image` in `.state`. The following
lines contain `PATHHEX SIZE`. A blank line ends the index. The raw UTF-8
sources follow in index order and occupy exactly their declared byte counts.
The first read freezes that fid's snapshot. A paused timeline allows these
reads.

Write `break-line-if LINE PATHHEX EXPRESSIONHEX` to install a conditional
point. Each value after the line is a separate lowercase hexadecimal UTF-8
field. Expressions occupy up to 256 decoded bytes. `break-line` replaces
a condition with an ordinary point. `clear-line` removes either kind. An
enabled conditional point adds its expression in hexadecimal as the fourth
field of its `debug.point` row.
[Condition syntax and examples](../../ide/DEBUGGER.md#scripts-and-conditional-breakpoints)

## Select an AS task

When the task selector is available, `debug.target` identifies the selected
VM and each `debug.task=ID STATE` row identifies a live task. ID zero is
the timeline. State `r` is running, `p` is a requested pause or a paused
timeline, and `s` is a retained stop.

Write `task ID` to select a live task or the timeline. Write
`interrupt-task ID` to request a pause for the observed selection.
A changed selection rejects that request. The worker publishes its copied
frames and Watch data at a rooted checkpoint. `step`, `next` and
`continue` use the selected stop ID. Stop IDs are unique across the paired
session. Source-line commands target the timeline.

Pausing one worker leaves the timeline and the other workers eligible to run.
A task that finishes while selected leaves `debug.state=gone` until a new
selection. A pending pause in a blocked native call takes effect at an AVM1
checkpoint after the call. Closing the paired transport retires the movie
and cancels and joins its remaining workers.

[IDE selector](../../ide/DEBUGGER.md#debug-asinc-tasks) ·
[Integration test](../../ide/tests/check_flash_debug_tasks.py)

## Live function timings

Launch the player with `VM_FUNCTION_PROFILE=1`. A fresh read-only
`.state` fid captures the process totals at the current owner turn,
including while an AVM1 debugger stop is retained. Reads preserve the
debugger stop, timings and normal exit report. Timings cover completed
functions from the player and its AS workers. They accumulate for the
process across loaded movies.

| Field | Meaning |
| --- | --- |
| `profile.enabled` | `1` when function timing is enabled, otherwise `0`. |
| `profile.sites` | Number of distinct positions with completed timings. |
| `profile.dropped` | Calls omitted by the site quota or allocation failure. |
| `profile.row.0` … `profile.row.5` | Up to six complete rows, highest inclusive elapsed time first. Rows are limited by the remaining snapshot space. |

A row contains the module and function labels, site identity, call count,
sum and maximum in nanoseconds, separated by spaces. Labels use percent
escapes for delimiter and other nonidentifier bytes. A trailing `~` marks
shortened text. Empty labels use `-`. Elapsed time includes nested calls
and waits. Active invocations contribute after returning.

The same file includes owner CPU, runtime activity and GC measurements.
The paired [IDE profile pane](../../ide/DEBUGGER.md#live-profile) reads them on demand.

[Player snapshot](../src/styxrpc/playback_snapshot.c#L51)
