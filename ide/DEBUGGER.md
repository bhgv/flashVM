# Debug FlashVM and DisVM from the IDE

[Русский](DEBUGGER.ru.md) · [MDI/SDI](MDI-SDI.md)

Open **Debug → Panels** for the position, stack and Watch
windows on the shared desktop. Later commands update the same windows.
The IDE uses the [typed debugger session](dis/bridge/idedebug.m)
for commands and copied snapshots.

## Attach to a target

| Menu item | Capability supplied by the host |
| --- | --- |
| **Flash** | A Styx mount of a separate player at `/debug-target`. The IDE opens `/debug-target/.state`. |
| **Dis** | Two connected streams to an external DisVM started with `--debug-fds`. Pass the IDE's ends as `--fd 8 CONTROL --fd 9 REPLIES` before the mounted launch separator. A delegated mount can supply the streams at `/debug-target/commands` and `/debug-target/replies`. The IDE selects the first available PID. |

For an external FlashVM player, select **Flash** and then **Cont.**. Attaching
for the first time pauses the timeline. **Pause** requests a stop at the next
action boundary. **Break** sets a breakpoint at the current action, and
**Clear** removes it when working with bytecode. The source controls are
described below. **Step** enters calls and **Next** steps over them.
**Detach** releases the IDE session. A stopped target remains available
for reattachment.

The desktop follows stops and resumes in the background. FlashVM reports
the AVM1 offset, the source and line when a map is loaded and the active
engine in each frame. DisVM reports the module path and the original Dis PC.

- [FlashVM protocol and command example](../flashVM/doc/STYX_RPC_DEBUG.md)
- [DisVM supervisor](../disVM/runtime/debugger/)
- [DisVM live process regression](../disVM/runtime/test_retained_debug.py)

## Watch

Open **Debug → Watch** to bring the independent panel forward. In the paired
IDE, use **Tree** to expand a stopped frame and follow a reference. A repeated
object number denotes a shared object. A cycle ends the current branch.
Select an object, then open **Links** to see its incoming and outgoing edges.
Click **Pin** on a row to show it in **Pins** at later stops of the same target.
The runtime clears values on resume. **Partial snapshot** means the target
reached an inspection limit or encountered an opaque object.

The AVM1 view shows materialized arguments, local variables and own data
properties. The Dis view shows the innermost retained frame and its managed
reference edges. With a matching Limbo symbol map, an unambiguous parameter
or local name replaces its byte-offset label. Unnamed slots keep the offset.
Both views use copied data from the current stop.

### Navigate Limbo source

Compile the program with debug information and make the matching
`.sbl` and authored source available in the IDE's VFS.

```sh
limbo -g -o example.dis example.b
```

The IDE looks for `example.sbl` beside the resolved module path, then at
`/example.sbl` in the IDE workspace for a different target namespace.
Relative source paths resolve from that map's directory. Keep the executable
and symbols from the same build. The debugger checks module name and instruction
count. Scripts launched from `.bs` already hold their symbol map in memory.

- **Source** opens the normal code editor at the line of the stopped frame.
- **Definition** goes to the declaration of a selected named local.
- **Next use** goes to the next reference within the declaration's scope and
  wraps at the end. The lookup skips comments, strings and qualified member
  names. A shadowed or otherwise ambiguous name yields a message in Watch.

Navigation uses the current editor revision. A result from a superseded
stop or changed buffer is discarded. An IDE with a separate workspace can
open a local copy of the exact source used to build the remote module.

[Two-process Watch scenario](tests/check_paired_watch.py)

### Navigate ActionScript source

Start the debug target with `flashvm_styx_player --symbols movie.swd` in
addition to its connection options. Use the SWD generated for the SWF's
DebugID. Expose the corresponding `.as`, `.as1` or `.as2` file in the IDE's
workspace and attach via **Debug → Flash**. The IDE tries the authored name
and then the same basename at its workspace root. The Watch **Source**,
**Definition** and **Next use** commands use this file and the copied
innermost AVM1 frame. [SWD loading and .state fields](../flashVM/doc/STYX_RPC_DEBUG.md#load-source-symbols)

With the matching SWD loaded, put the caret on an executable line in the
saved AS1/AS2 source and choose **Debug → Break**. **Clear** removes that
point. You can set points before starting the paused movie. With a debugger
pane active, Break/Clear use the last observed stop.

A red dot beside a line number shows a source breakpoint confirmed by the
player. Dots follow the scrolled lines. Clearing a point, replacing the
movie or detaching refreshes the markers from the selected target.

At a mapped stop, **Step** moves to the next source line or enters a call.
**Next** steps over calls. Explicit breakpoints in called functions still
stop the target. At an unmapped stop the same buttons step by AVM1 action.
**Source** in Watch takes you to the current stop.

## Debug asinc tasks

Attach to the paired FlashVM player and start the movie. **Debug → Watch**
has a **Tasks** tab with the timeline and the current AS workers. Select
a worker, then use **Debug → Pause**, **Step**, **Next** or **Cont.**.
The **Tree**, **Links** and **Pins** tabs show the selected stop. Selecting
another worker preserves any stops already held. Select **Timeline** to
control the movie again.

A worker accepts a pause at its next AVM1 checkpoint. A task waiting in a
native call can report a pending pause until the call returns. Worker
stepping uses AVM1 actions. Source breakpoint markers show the timeline
context's SWD points. [Compiled task regression](tests/check_flash_debug_tasks.py)

## StyxRPC

Start both hosts with `STYXRPC_DIAGNOSTICS=1`. Open **Debug → StyxRPC** to
sample the C SDK transport and the peer's named registry. The report shows
the attached player or, when using a Dis target, the IDE's own paired link.
Server turns, pending I/O, maximum dispatch time and queued reply bytes
come from the server. Named queue occupancy and traffic come from the peer.

[Counter definitions and C/Limbo access](../lib/styxrpc/DIAGNOSTICS.md)

## Live profile

Select **Debug → Profile** to sample the attached target. A paired IDE with
no attached target reads its own FlashVM player through `/rpc/.state`.
The session reads the snapshot on its own thread. The desktop continues
handling input and reuses the same read-only panel for later samples.
Use Page Up and Page Down to inspect the rest of the report.

The FlashVM panel shows owner CPU, resident memory and the longest GC
capture and commit turns since context creation. The DisVM panel
shows the busiest sampled OS thread and resident memory on Linux. A first
CPU sample establishes the baseline for the next one.

Start the target with `VM_FUNCTION_PROFILE=1` to collect the function rows.
The panel shows up to six sites by aggregate elapsed time, with call count,
total and maximum duration. These durations include nested calls and
waits. Sites without a completed call do not contribute a row. Both a
running target and a retained stop can be sampled. A read preserves the
current stop and the accumulated timings.

- [FlashVM state fields](../flashVM/doc/STYX_RPC_DEBUG.md#live-function-timings)
- [DisVM command](../disVM/runtime/DEBUGGER.md#live-profile)
- [Desktop profile fixture](tests/paired-profile.as)
- [Desktop profile reader](dis/bridge/idedebug_profile.b#L143)
