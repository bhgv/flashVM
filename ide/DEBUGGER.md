# Debug FlashVM and DisVM from the IDE

[Русский](DEBUGGER.ru.md) · [MDI/SDI](MDI-SDI.md)

Open **Debug → Panels** for the position, stack and stopped-frame data
windows on the shared desktop. Later commands update the same windows.
The IDE uses the [typed debugger session](dis/bridge/idedebug.m)
for commands and copied snapshots.

## Attach to a target

| Menu item | Capability supplied by the host |
| --- | --- |
| **Flash** | A Styx mount of a separate player at `/debug-target`. The IDE opens `/debug-target/.state`. |
| **Dis** | Two connected streams to an external DisVM started with `--debug-fds`. Pass the IDE's ends as `--fd 8 CONTROL --fd 9 REPLIES` before the mounted launch separator. The IDE opens `/.fd/8` for commands and `/.fd/9` for replies and selects the first available PID. |

For an external FlashVM player, select **Flash** and then **Cont.**. Attaching
for the first time pauses the timeline. **Pause** requests a stop at the next
action boundary. **Break** sets a breakpoint at the current action, and
**Clear** removes it. **Step** enters calls and **Next** steps over them.
**Detach** releases the IDE session. A stopped target remains available
for reattachment.

FlashVM reports the AVM1 offset, the source and line when a map is loaded,
the active engine in each frame and up to four local values per frame.
DisVM reports the module path, PC and up to twelve data words per frame.
Managed pointers appear as `ref` or `nil`. Dis source-line mapping and
expression evaluation in the panels remain separate features.

- [FlashVM protocol and command example](../flashVM/doc/STYX_RPC_DEBUG.md)
- [DisVM supervisor](../disVM/runtime/debugger/)
- [DisVM live process regression](../disVM/runtime/test_retained_debug.py)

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
