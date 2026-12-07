# ActionScript GC, workers and channels

## Installation and dispatch

Call `fvm_extensions_install(context)` before executing AVM1. It installs five
context-owned global namespace objects: `gc`, `thread`, `channel`, `metatable`, `mutex`. Installation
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
| `thread.run(name, input?, sharedChannel?)` | Snapshot named functions and input, start private VM |
| `thread.runSuspended(...)` | Same snapshot, wait for start |
| `thread.join(handle, ...)` | Join all validated unique handles; one gives its result, several give an indexed result table |
| `thread.stopRequested()` | Cooperative cancellation state in current worker; false in host VM |
| `thread.sleep(seconds)` / `sleepMs(ms)` / `sleepUs(us)` | Nonnegative duration, best-effort OS sleep with cancellation checks |
| `handle.start()` | Idempotent start |
| `handle.stop()` | Request cancellation; also wakes suspended worker |
| `handle.state()` | 0 suspended, 1 running, 2 finished, 3 joined |
| `handle.join()` | Wait, return result; joins implicitly start suspended workers |
| `handle.ret()` | Undefined while unfinished, otherwise cached result |

`thread.run` and `thread.runSuspended` pass an input snapshot and a result snapshot in separate, unnamed UniBus S-records. The records stay in process and need no session, VFS path, or queue for the call and reply. Their graph payload preserves supported cycles and repeated objects. The optional `sharedChannel` is a separate, explicitly supplied channel.

With the Styx SDK enabled, each frame is read over a private already-open fid using bounded Styx reads. The worker endpoint runs in-process, with no VFS path, and the same record remains the UniBus payload. A build without the SDK reads the detached record directly.

With a Styx session in the [paired](STYX_RPC_PLAYER.md#connect-two-flashvms) or [standalone](STYX_RPC_LOCAL_CHANNELS.md) player, a worker record can carry live `ref` operands inside a graph. The sender obtains a private lease through Styx before publishing the record. The receiver opens its own references on the same session, so references in the result remain usable after the worker exits. The worker runs in its launching process. Reads and writes of the shared cells reach their issuer over Styx. Builds without a Styx service support value snapshots.

Use `runSuspended`, `sleepMs` and `sleepUs`. Rebuild SWFs using the older spelling before running them in FlashVM 0.2005.

Worker inputs/results support primitives and ordinary object graphs. Copies
preserve cycles and aliasing within each snapshot, with no shared VM objects.
Mutating input after `runSuspended` leaves the worker's input intact. Named
function definitions are copied at creation; host globals, arbitrary native
registrations and closures are not copied. Standard namespaces are installed in
the worker. An optional shared channel is published as `sharedChannel`; each VM
owns its own GC wrapper around the same retained native channel handle.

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

A build or context without a shared Styx service uses the local adapter.
The older `sharedChannel` argument applies to that adapter. With Styx, pass
the token as a regular worker argument and open a separate fid.

[Two-process check](STYX_RPC_PEER_CHANNELS.md#run-acceptance) · [Protocol and C API](../../lib/styxrpc/reference/private_channel.md)

[Channel wait modes](AS_CHANNEL_OPTIONS.md) apply to the operations below.

| Method | Contract |
| --- | --- |
| `new Channel(capacity?)` | Create wrapper; default / zero is unbounded |
| `ch.send(value)` | Wait for space, snapshot objects, return true |
| `ch.send(value, channel.NOWAIT)` | True on enqueue, false on full open queue |
| `ch.recv()` | Wait for message, copy into receiver VM |
| `ch.recv(channel.NOWAIT)` | Undefined when empty/open; otherwise message |
| `ch.ready()` / `ch.pending()` | Readiness / queue-count snapshots |
| `ch.capacity(n)` | Set capacity; existing messages retained |
| `ch.close()` | Wake waiters; sends fail, queued messages remain drainable |

Empty closed queues and sends to closed queues return [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Readiness
cannot guarantee the next receive will complete immediately with multiple
consumers. Undefined messages and an idle `recv(channel.NOWAIT)` have the same return value;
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

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_channel_recv_value` | function | [include/flashvm/transfer.h:29](../include/flashvm/transfer.h#L29) |
| `fvm_channel_send_value` | function | [include/flashvm/transfer.h:24](../include/flashvm/transfer.h#L24) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_extensions_install` | function | [include/flashvm/extensions.h:19](../include/flashvm/extensions.h#L19) |
| `fvm_extensions_wrap_channel` | function | [include/flashvm/extensions.h:25](../include/flashvm/extensions.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
