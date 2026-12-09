# Retained continuation debugger

[Move a running Dis program](../examples/live-migration/README.md)

Native namespace summary and revision-checked text pages are now available for
retained guests: [contract and fields](NAMESPACE-DEBUG.md). No heap inspection
or global stop is needed; shared peers continue changing their own group.

DisVM contains its own native supervisor and bounded command protocol. Running
and inspecting it requires no installed GDB, Python interpreter, debugger library
or external service. Python programs in `tools/` and the examples are optional
host clients, not runtime dependencies. OS threads and system calls remain host
facilities. The execution profile remains dedicated native threads, exclusive=0.

Enable explicitly before starting guests:

```
disvm --debug /private/new-endpoint --jit application.dis
disvm --debug-fds 3 4 --jit application.dis
disvm --gdb --jit application.dis
```

`--debug` creates a new mode0600 Unix socket, refuses an existing path and cleans
up only its own inode. `--debug-fds` duplicates separate inherited input/output
FDs>=3. Neither uses guest stdin/stdout. The private-pipe transport is also useful
on hosts that deny sockets. Protect the containing directory and inherited FDs.
Both native transports use the same protocol; no client package is required.
With `--debug-fds`, [`--debug-events FD`](debugger/debug-events.md) adds an
independent notification stream for stops and resident changes.
Add [`--debug-at-entry`](debugger/debug-at-entry.md) to hold the root at its
first instruction while the controller opens source and sets breakpoints.

`--gdb` must be the first flag. Only this explicitly selected launcher invokes
an installed `gdb` through PATH. It requests non-stop mode before loading the
runtime, forwards other VM flags and opens the GDB prompt. GDB target support
controls its actual stopping behavior; check it before relying on non-stop.
It can be combined with `--debug`. Native symbols depend on the build's debug
information. A missing GDB is an explicit launch error, not a runtime dependency.

## Commands and ownership

Start with `hello 0`. It returns `session` (32 random hex characters) and host PID.
Prefix every subsequent line with `@SESSION `; old sessions cannot control a
replacement VM through a reused endpoint/PID. One line is at most 1150 bytes before its newline,
response at most 4095 bytes. Commands are synchronous transport requests but
pause/terminate acceptance is asynchronous: poll status for acknowledgement.

| Command | Result or effect |
| --- | --- |
| `list AFTERPID` | Next resident with larger PID; iterate the live registry |
| [`tasks SELECTED`](debugger/tasks.md) | Bounded task roster and counts for the live registry |
| `status PID` | Copied location/opcode/error and pause acknowledgement |
| [`catalog INDEX`](debugger/catalog.md) | Copied names, paths and instruction counts of loaded modules |
| [`catalog-sbl INDEX REVISION OFFSET`](debugger/catalog-sbl.md) | One page of a compiled script's embedded symbols |
| `registers PID` | VM REG fields; running values are last publication |
| `operation PID` | Original Dis opcode and encoded operands |
| `pause PID` | Request a source-owned boundary/native reentry stop |
| `continue PID` | Release retained source continuation; original handler runs |
| `terminate PID` | Source applies termination and existing native cancellation |
| `step PID` | One original Dis instruction from a boundary pause only |
| `next PID` | Step over a call from a retained Dis boundary |
| [`step` or `next` with `PC END STEPS`](debugger/step-range.md) | Skip forward PCs in a source interval supplied by the controller |
| [`finish PID`](debugger/finish.md) | Run to the caller of the retained Dis frame |
| [`display PID pause\|start`](debugger/display.md) | Control the target's delegated FlashVM clock |
| `break PID PC [PATHHEX]` | Set a breakpoint at the original Dis PC in the named module |
| [`break-if PID PC PATHHEX INSTRUCTIONS PLAN`](debugger/break-if.md) | Set a breakpoint with controller-compiled comparison operands |
| `clear PID PC [PATHHEX]` | Remove the same module and PC pair |
| `backtrace PID INDEX` | One bounded frozen Dis frame, index<128 |
| `watch PID INDEX` | Copied values and reference edges rooted in one frozen frame |
| [`watch-page PID FRAME STEPS START PATH`](debugger/watch-page.md) | Copy the next range of a typed array or slice |
| [`watch-edit PID FRAME STEPS PATH OLDHEX NEWHEX`](debugger/watch-edit.md) | Change a declared scalar at an exact retained stop |
| `read PID stack\|mp FRAME OFFSET COUNT` | Up to64 bytes in a typed frame/MP extent |
| `object PID stack\|mp FRAME SLOT OFFSET COUNT` | Read object reached by a mapped strong-reference slot |
| `census PID` | On-demand deduplicated graph census from this source's published GC roots |
| `profile 0` | Process measurements and up to six ranked completed function timings |

Without `PATHHEX`, break and clear use the resident's currently published
module. The extended form uses the exact lowercase hex path reported by
`backtrace`. It can register a point before the resident enters that module.
The owner checks both the exact path and the live instruction count before
stopping. Each resident holds up to 16 points. See the [two-module test](test_debug_module_points.py).

Memory reads require `retained:true`, use ordinary shared range guards and
cannot accept arbitrary native addresses. Register pointer values are diagnostic
numbers, not address-read capabilities. No getter or guest callback is invoked.
The inspector has its own GC admission; it never executes another owner's Prog.

`watch` returns `graph`, `partial`, `steps` and `writable` for one retained
frame. The `writable` flag indicates that typed numeric edits are available.
The graph holds semicolon-delimited rows `parent target type name_hex value_hex`.
`fN` denotes a frame and `oN` an object in that reply. Repeated object IDs
identify aliases and cycles. A dash denotes an absent ID or empty byte field.
Frame roots use offsets such as `+64`. A matching symbol map supplies their
declared names separately and identifies named fields of nested records,
tuples and active pick variants. The graph copies up to 32 elements per
owning array within its total response budget.
A busy guard returns `error:"busy"` so the caller can retry while retained.
The read uses the same transient guards as census.

`backtrace` includes the stopped instruction coordinate `sourcepc`, the
instruction counter `steps`, and the copied logical module path `pathhex`.
`pc` is the frame's next or return coordinate. For a runtime-compiled Limbo
script, the optional `symbols` field uses ASCII
`line column path-hex function-hex offset:name-hex,...` with a dash for
an absent component. The debugger copies the embedded map without file I/O.
An IDE can use the typed [Limboscript.symbols](LIMBOSCRIPT-SYMBOLS.md) service on a separately loaded
`.sbl` with the exact module name and instruction count.

A spinning Dis loop stops at the next checked instruction boundary. A blocked
channel owner publishes its own TLS roots. A source in an audited native wait
publishes roots before leaving managed admission; the debug gate prevents its
managed reentry. This does not suspend an arbitrary OS syscall halfway through
its host side effects. Resume keeps the original C continuation/TLS registers;
REG snapshots are never used to restore or migrate the source.

In debug mode a managed exception stops before `handler()` destroys frames or
exception state, including first-chance caught exceptions. The original stack,
process roots and exception remain retained until explicit continue/terminate.
Other guests and GC continue. Continue delivers the existing handler; continuing
an unhandled exception retires that source and makes final application status
nonzero without killing unrelated guests. Terminate is an explicit debug action.
An unreleasable continuation reports `fault_stop_refused`, not a false freeze.
Step refuses fault/native/idle stops: it never replays an uncertain operation.

Disconnect preserves held targets. Pipe EOF does not resume them; socket clients
can reattach. Pipe response timeout/truncation means unknown outcome, not success;
query status through a usable connection before another control action. Debug
shutdown wakes gates and joins the inspector before GC shutdown, then frees cards
only after source threads join. An abandoned pipe session may require an OS-level
process termination if no other controller owns its descriptors.

## Live profile

Send `profile 0` with the current supervisor token. The result is a single
bounded JSON reply and is independent of resident PID and stop state.
The inspector copies finished samples without entering guest heaps,
resuming a stopped guest or draining the exit report.

With `VM_FUNCTION_PROFILE=1` at startup, `profile.enabled` is 1.
`profile.sites` counts all positions with finished samples and
`profile.dropped` counts calls omitted by quota or allocation.
`profile.row.0` through `profile.row.5` hold module, function, entry PC,
completed calls, inclusive total and maximum nanoseconds separated by
spaces. Labels use the same percent escapes as the exit report and can
be shortened with `~`. For long module paths the row keeps the filename.
Calls that the execution engine inlines have no
separate activation. Inclusive duration includes nested calls and waits.

On Linux, `process.threads` and `process.rss_bytes` describe the process.
`process.busy_tid` and `process.busy_cpu_percent` use the highest CPU rate
among up to 48 sampled threads matched by native ID and creation time.
Unavailable values, including the first CPU interval, are reported as
`unavailable`. Function timing can be disabled while these process
measurements remain available.

[Supervisor implementation](debugger/profile.c#L53) · [Native response probe](test_live_profile.py) · [IDE profile pane](../../ide/DEBUGGER.md#live-profile)

## Census scope

Census traverses published stack extents, module roots, exval and mapped strong
edges using query-local native storage; no permanent per-object accounting table
is added. Aliases/cycles are deduplicated while incoming guards stay held.
Counts are reachable objects and allocator capacity bytes (including header/slack),
not requested payload/RSS or exclusive per-thread ownership. Shared graphs must
not be summed across thread reports. Unrelated process roots, native queues,
off-arena allocations and host resources are outside this one-source graph.

Bounds:256 objects,384 fields,4096 map bytes,128 frames,64 extents. Status bits:
complete1,limit2,busy4,invalid8,opaque16. A limit preserves only a partial prefix;
busy/invalid zero the counts. Opaque edges cannot establish completeness. These
results are a debug observation, not a GC marking/retention operation.

## Native JIT failures and original Inferno

Original Inferno exposes process control/stack debugging through `emu/port/devprog.c`:
`dbgxec`, `/prog` controls and `progstack`; `pctab` maps native PCs back to Dis PCs.
Linux `emu/Linux/os.c` translates SIGILL/SIGBUS/SIGSEGV/SIGFPE through `disfault`.
This references the pinned source design, not permission to import its original
single-executor assumptions into the native multi-thread runtime.

See [JIT quarantine](JIT-QUARANTINE.md) for whole-function fallback and logs.
Built-in retention covers managed throws, audited native waits and now admitted
synchronous integer/basic REAL scalar RX faults. [RX signal contract](JIT-SIGNALS.md) specifies
actual-PC checks, CPU context, cleanup/admission gates and remaining unsafe-fault
limits. `native-registers PID` returns the copied named integer CPU context;
`registers PID` remains VM REG. Arbitrary host/helper faults, corrupt native memory,
extended vector state and arbitrary native-frame retention remain outside that guarantee.
GDB can inspect such faults independently when explicitly selected.

Base FP/SIMD snapshots and REAL fault policy: [EN](JIT-FP.md), [RU](JIT-FP.ru.md).
