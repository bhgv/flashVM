# ActionScript GC, workers and channels

Continuation / plan: [AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](AIR_COMPATIBILITY_ROADMAP.md).

## Installation and dispatch

Call `fvm_extensions_install(context)` before executing AVM1. It installs five
context-owned global namespace objects: `gc`, `thread`, `metatable`, `mutex`, `Channel`, `Mutex`. Installation
is idempotent when all five remain installed; conflicting or partially replaced
globals return [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47), without overwriting user globals. Ordinary
contexts remain unchanged until installation. The C89 interface is declared in
`flashvm/extensions.h`; the implementation is C++98 and uses internal containers.

Methods bind to their receiver. A script function or global native function with
the same name cannot intercept an installed method. Current AVM1 supports named
functions rather than general function-valued properties or lexical closures.
Workers therefore accept a **function name string**. `CallMethod` executes these
methods directly; no compiler changes are needed for ordinary dot-call syntax.
Custom operators `<-`, `?-` and extended literals are not implemented.

## GC namespace

| Method | Result / contract |
| --- | --- |
| `gc.collect()` | Full object collection, returns number reclaimed |
| `gc.step()` | Threshold-triggered collection, returns number reclaimed |
| `gc.mode(mode)` | Set -100..100, suspended=101, full=102; full does one pass |
| `gc.state()` | Stored mode; one-shot full does not change it |
| `gc.count()` | Current live object count |

Only the trusted GC methods can collect during native method dispatch; their
receivers and arguments are rooted. Other native callbacks retain the previous
reentry guard. Calling GC from a native callback or an active finalizer is still
rejected or deferred according to the C API. See `GC_COMPLETION.md`.

## Thread namespace and handles

| Method | Contract |
| --- | --- |
| `thread.run(name, input?)` | Snapshot named functions and input, start private VM |
| `thread.runSuspended(...)` | Same snapshot, wait for start |
| `thread.join(handle, ...)` | Join all validated unique handles; one gives its result, several give an indexed result table |
| `thread.stopRequested()` | Cooperative cancellation state in current worker; false in host VM |
| `thread.sleep(seconds)` / `sleepMs(ms)` / `sleepUs(us)` | Nonnegative duration, best-effort OS sleep with cancellation checks |
| `handle.start()` | Idempotent start |
| `handle.stop()` | Request cancellation; also wakes suspended worker |
| `handle.state()` | 0 suspended, 1 running, 2 finished, 3 joined |
| `handle.join()` | Wait, return result; joins implicitly start suspended workers |
| `handle.ret()` | Undefined while unfinished, otherwise cached result |

Since 0.2015 `thread.run` and `thread.runSuspended` send input and result as
separate UniBus S-records through private one-message Styx queues. The worker
runs in the launching process with its own heap. Graph snapshots preserve
cycles and repeated objects. A live `ref` retains access to its issuer's cell.
The receiver attaches its own lease before retiring the transport queue, so a
reference returned by a worker remains usable after the worker exits.

For additional messages, pass `port.token` in the input value. The worker
opens its own fid with `new Channel(token)`. Named functions are copied into
the worker at launch. Host-supported transferable native objects retain their
local capabilities within the process. Launch requires a
[Styx channel service](STYX_RPC_LOCAL_CHANNELS.md).

`join`/`ret` cache decoded object results on the worker wrapper, which traces them
as GC edges. Repeated results keep identity in the receiving VM. Dropping the
wrapper and collecting releases its result graph, requests stop and joins the
OS worker before releasing native storage. Context teardown performs the same
cleanup. AVM1 cancellation is checked at instruction safe points (every 64
instructions); builtin channel waits and sleeps also check it. Nested script-worker joins also poll cancellation and request stop on their child.
Arbitrary native callbacks cannot be forcibly interrupted. Explicitly
join workers when predictable cleanup latency matters. Self-join is rejected.

Worker errors propagate as [`FVM_Result`](../include/flashvm/flashvm.h#L42) from AVM1 execution / C method calls.
There is no ActionScript exception-object mechanism in this subset. Undefined
as `ret` can mean either unfinished work or an actual undefined result; inspect
state when the distinction matters. Multi-join validates all handles before
starting and joins remaining workers even when one reports an error.

## Channels

In the paired player since 0.2013 and the [standalone player](STYX_RPC_LOCAL_CHANNELS.md)
since 0.2014, `new Channel([capacity])` creates an anonymous FIFO of UniBus S-records over Styx.
Omit capacity or pass zero for a growing queue. A positive capacity counts
whole messages. A single message can combine value snapshots and live
references. Assign through the received field to write to its shared cell.

Delegate `ch.token` to a participant on the same session, which can open
its own fid with `new Channel(token)`. Keep the original open through
admission. The token grants reads and writes. `close()` retires one fid.
The last close releases the queue and its unread leases. Local and remote
participants use the same FIFO. Use [vfs.chan](STYX_RPC_NAMED_CHANNEL.md)
to open by path.

Since FlashVM 0.2015, the default anonymous constructor uses Styx. A native
Linux64 build uses the service from the workspace by default. A build
without the service reports [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48)
for anonymous channel construction. `Styxnamed.open` accepts the same token
in Limbo. [ActionScript and Limbo example](../../lib/styxrpc/tests/flashvm/PRIVATE_CHANNEL.md).

Use `new Channel("local", capacity)` for a FIFO shared by AVM contexts in one FlashVM process. The capacity is a nonnegative integer. Zero leaves the queue unbounded. Pass the channel object to an `asinc` function or an AS3 `Async.run` task. Each context gets its own wrapper. Ordinary graphs are copied and a direct `Ref` message retains a local cell. Closing any wrapper closes the shared queue. Received references retain their own cell leases. [AS3 live references](AS_VARIABLE_REFS.md#as3-in-swf-9)

UniBus permits an encoded `L` of up to 16 MiB per S-record. Styx carries the
record in chunks up to the negotiated message size.

[Two-process check](STYX_RPC_PEER_CHANNELS.md#run-acceptance) · [Protocol and C API](../../lib/styxrpc/reference/private_channel.md)

[Channel wait modes](AS_CHANNEL_OPTIONS.md) apply to the operations below.

| Method | Contract |
| --- | --- |
| `new Channel(capacity?)` | Create wrapper; default / zero is unbounded |
| `ch.send(value)` | Wait for space, snapshot objects, return true |
| `ch.send(value, Channel.NOWAIT)` | True on enqueue, false on full open queue |
| `ch.recv()` | Wait for message, copy into receiver VM |
| `ch.recv(Channel.NOWAIT)` | Undefined when empty/open; otherwise message |
| `ch.ready()` / `ch.pending()` | Readiness / queue-count snapshots |
| `ch.capacity(n)` | Set capacity; existing messages retained |
| `ch.close()` | Retire this fid. Other participants may still drain the queue |

Operations on a closed fid return [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Readiness
cannot guarantee the next receive will complete immediately with multiple
consumers. Undefined messages and an idle `recv(Channel.NOWAIT)` have the same return value;
use an envelope object if that distinction matters.

`fvm_extensions_wrap_channel(context, nativeHandle, &object)` provides an
embedding bridge. It retains the native handle; storing the wrapper in a global
or a pin keeps it alive. The wrapper releases its reference on reclamation.
Final native release must occur after all native users have stopped.

## Graph transfer C API

`flashvm/transfer.h` exposes [`fvm_channel_send_value`](../include/flashvm/transfer.h#L24) and
[`fvm_channel_recv_value`](../include/flashvm/transfer.h#L29). Named/indexed properties, prototypes and metatables
are copied iteratively; cycles and repeated references survive. Source VM
reclamation/destruction after a successful send is safe. Limits and the supported native codecs are described in
[FILE_CHANNELS.md](FILE_CHANNELS.md). Since development 0.3 snapshots have a bounded,
versioned pointer-free binary format that is also used by file channels.
Boxed Boolean, Math, TextFormat and host-created TextField state have codecs;
application native callbacks require stable registered identities. Mutex/channel capabilities are shared through memory queues; other live resource
handles and arbitrary closures remain unsupported. Plain receive leaves graph
packets in the queue; context-aware receive decodes them transactionally and
consumes rejected records. TCP/UDP/TLS transports remain future work.

`new Channel("file", path[, mode])` accepts `r`, `w`, `rw` (default).
File EOF and capacity/count behavior differ from memory queues as documented
in FILE_CHANNELS.md. `metatable.attach(value, table)` returns a value with metadata;
`metatable.get(value)` retrieves its table. ABI 2 adds primitive metadata and
requires rebuilding native clients.

## Evidence and limits

`tests/actionscript_extensions.cpp` builds and executes real AVM1 instructions,
checks method dispatch, worker states, object/string results, input snapshot
isolation, shared channels, cached result roots, multi-join, cancellation and GC
cleanup. `channel_graph_transfer` checks cyclic graph identity, source destruction,
prototype/index edges, unsupported callbacks and legacy receive behavior.
`gc_deep_graph` marks and sweeps a 12,000-object cycle without recursive tracing.
`channel_close_races` exercises shutdown races for blocked producers/consumers.

See `VALIDATION.md` for actual commands, platforms and untested areas. This is a
tested extension to the documented AVM1 subset, not full Flash Player or arbitrary
ActionScript compatibility. Strings retain context lifetime; LeakSanitizer,
allocation-failure injection throughout the VM and native Windows/macOS/Android
runtime validation remain outstanding.

Shared mutex/channel transfer and debugger: [English](MUTEX_CHANNEL_DEBUG.md) / [Русский](MUTEX_CHANNEL_DEBUG.ru.md).

## Pointer delivery in a paired AS3 client

`flashvm.StyxTerminal.enableStagePointer()` lets an authored desktop use
AS3 Stage listeners for mouse delivery. The host resolves the display target
once per transition. For an editable TextField it uses that target to place
the caret on press or extend the active selection on drag. Release, pointer
cancellation and detachment retire the text capture.

The opt-in belongs to the active Stage. It bypasses the legacy mouse
ClipActions broadcast for that Stage. Keyboard ClipActions and the input
route of an isolated movie preview keep their ordinary delivery.

## Test Movie in a paired AS3 client

The graphical paired player binds preview methods to the host-owned
`flashvm.StyxTerminal`. Call them on the desktop movie owner.

- `openMoviePreview(hexSWF)` opens the counted hexadecimal SWF in an isolated
  preview thread. The returned handle belongs to the calling context.
- `tickMoviePreview(handle)` requests a frame and returns
  `[rate, revision, image, output]`. The rate is frames per second, the revision
  changes when a copied bitmap arrives, and the output is the latest trace text.
  The bitmap or trace may initially be null. A stopped preview returns null.
- `pointMoviePreview(handle, phase, x, y)` queues a pointer sample. Phases 1, 2
  and 3 mean motion, press and release. Coordinates are guest-stage pixels.
  The Boolean result reports whether the mailbox accepted the sample.
- `moviePreviewClock()` returns monotonic elapsed milliseconds. The desktop
  uses it to pace requests according to the guest frame rate.
- `closeMoviePreview(handle)` retires and joins the exact guest thread, including
  on a repeated close. Call it when dismissing the preview.

[Host binding](../include/flashvm/movie_preview.h) ·
[AS3 presentation](../../ide/as3/WorkspaceMovie.as3)

## System clipboard in the paired AS3 editor

`flashvm.StyxTerminal.editorClipboard(value)` is available on the paired
SDL desktop owner. Pass `null` during Ctrl+V to read an independent string
from the system clipboard, including empty text. A rejected or failed read
returns `undefined`. Pass the selected text during Ctrl+C or Ctrl+X to write
it. A primary pointer release can also authorize one write from a visible
Copy control. The Boolean result reports whether SDL accepted the text.
An exchange consumes that input gesture. The native clipboard limits text to
65,536 UTF-8 bytes.

[Host binding](../src/styxrpc/player_view_clipboard.inc) ·
[Editor selection](../../ide/as3/WorkspaceSource.as3)

## Recovered reports in the paired AS3 desktop

`StyxTerminal.readCrashReport()` returns the pending combined diagnostic
text. It returns undefined when no new report is pending and null when
the launcher has no report directory. `dismissCrashReport(text)` records
the exact report the user closed. A later report stays pending.

`readCrashSource(path, packaged)` reads a bounded source from the workspace
or the installed asset tree and returns undefined if the source cannot be
read. The read-only viewer resolves recorded frame locations with this
service. [AS3 report window](../../ide/as3/WorkspaceCrashReport.as3) ·
[Report storage](../src/styxrpc/player_crash_reports.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_channel_recv_value` | function | [include/flashvm/transfer.h:29](../include/flashvm/transfer.h#L29) |
| `fvm_channel_send_value` | function | [include/flashvm/transfer.h:24](../include/flashvm/transfer.h#L24) |
| `fvm_extensions_install` | function | [include/flashvm/extensions.h:19](../include/flashvm/extensions.h#L19) |
| `fvm_extensions_wrap_channel` | function | [include/flashvm/extensions.h:25](../include/flashvm/extensions.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
