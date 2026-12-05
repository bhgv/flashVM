# DisVM continuation transfer reference

[Русский](MIGRATION.ru.md) · [Runnable example](../examples/live-migration/README.md) · [Private debugger](DEBUGGER.md) · [Mounted transfer command](MIGRATION-MOVE.md)

## Source commands

The source uses `--native-spawn --migration-source` and an explicitly enabled
private debugger transport. The opt-in retains the exact bytes parsed for its
loaded modules and tracks native address-producing instructions.

| Command | Result |
| --- | --- |
| `pause PID` | Request a retained instruction boundary for one owner. |
| `migration-freeze PID` | Request a stop across the source job, then report whether all residents are at interpreter boundaries. |
| `engine PID interpreter` | Select the interpreter once the source is retained. |
| `migration-frame PID INDEX` | Read the frame, original instruction index, module-instance index and source image size. Index zero selects the innermost frame. |
| `migration-code PID INDEX OFFSET COUNT` | Read up to 1024 exact code bytes as hex. |
| `migration-state PID` | Capture one continuation and return its total byte count and stop sequence. |
| `migration-state PID OFFSET COUNT` | Read up to 1024 snapshot bytes with the same sequence. |
| `migration-retire PID SEQUENCE` | Retire the exact frozen job for the original manual protocol. For receiver-confirmed activation use [`migration-move`](MIGRATION-MOVE.md). |

A partial read with a different sequence belongs to a different stop. A
prepared but uncommitted continuation is discarded when its receiving session
closes. The source remains available if preparation fails and the controller
has yet to request retirement.

## Destination commands

Use `--styx-serve-fd FD --persistent --receive-for-transfer NAME.dis`. The
ordinary DisVM Styx upload accepts the complete continuation as the contents
of this reserved RAM slot. The C upload API is `styxdisupload`. The runtime
CLI uses the same API with `--styx-mount-fd FD --upload PATH NAME.dis`.

From the same caller in the delegated session, use
`Vfsnative.runargs("/peer/programs/NAME.dis", command)`. A result of `1`
acknowledges success.

| Byte array | Effect |
| --- | --- |
| `array of byte "disvm-transfer-prepare"` | Parse the embedded code and privately allocate and validate the module data, objects, stack and logical registers. |
| `array of byte "disvm-transfer-source"` | Prepare a mounted transfer and pin the original caller's existing Styx program context. Used by `migration-move`. |
| `array of byte "disvm-transfer-start"` | In a mounted transfer, read the source's one-use permission, activate all owners, then acknowledge activation. The same caller can repeat the request to confirm an existing activation. |
| `array of byte "disvm-transfer-wait"` | Report the mounted transfer's final execution result. The request belongs to the same caller and slot. |
| `array of byte "disvm-transfer-commit"` | Original manual protocol. After manual source retirement, activate the prepared group and report its execution result. |

The receiver activates a prepared slot once, for the caller that prepared it.
Preparation opens the numbered capabilities in that caller's existing Styx
context. The export holds the exact files and variable tree through destination
completion, including across source retirement. See [interrupted mounted
transfers](MIGRATION-MOVE.md#interrupted-transfer) for the recovery rules.

The new resident executes its first instruction in the interpreter and
then follows the destination's engine configuration. Its private VFS exposes
the original code under `/programs/NAME.dis`. For code-only preparation,
upload a plain `.dis` image and call `Vfsnative.run`. That returns after
parsing without creating a resident.

## Supported state

A snapshot can include related residents in the same namespace. The individual
descriptor views in that job may differ. The receiver opens each exact view and
preserves descriptor numbers, aliases, visibility and open positions.
It also restores the original parent links and the PIDs seen by Dis code.
A parent can pass a saved child PID to `Processctl.kill`, `killwait` or
`cancelwait` after the move. New members receive unused PIDs from the same
job's counter. The private debugger and native diagnostics on the receiver
show IDs from its local resident registry.
Every resident has a complete original Dis stack, with up to
128 frames. The graph preserves multiple module images, module instances and
caller links, module data, scalar cells, strings, arrays, views, records and
their shared or cyclic references.

The source withdraws an unmatched local `recv`, `send` or blocking `alt`
under the ordinary channel completion claim. A transfer that wins that
claim completes before the snapshot. The receiver reissues withdrawn waits
in their original registration order before ordinary dispatch. It also
retains the buffered contents of local channels.

An admitted native read or write runs to completion on the source. Its
confirmed result and descriptor position are visible at the next
instruction boundary. An ordinary call that remains blocked keeps the freeze
pending. A local named-channel receive and the desktop's script diagnostic
receive can yield their idle wait without consuming an event. Native Sys.FD references
in a mounted transfer bind to the exact numbered descriptor grant of the
source, including connected stream handles supported by the ordinary Styx
export. The receiver uses the existing `.vfs` and `.var` grants of that same
source context.

Held `Vfsexport->Root` references are reattached to the exact providers
through the same Styx caller context. This includes the open streams and
channel root in a VFS-backed `Terminal.Session`. Existing `Vfsexport.intget`
and `Vfsexport.intset` operations on a captured integer cell go to the
original cell. The same cell remains accessible through the original
variable grant under `/.prog/.self/.var`. Persistent Dis channel proxies
returned by a provider keep the original provider lease and channel keys.
The receiver can continue their send, receive and selection operations.
The provider's queue stays with the original provider.

A loaded Styx library adapter is rebound through the receiving VM's configured
library mount. The captured compiler import group checks the interface before
the source retires. Give the receiver access to the matching library path
through `--library-fd` or `--library-bidir-fd`. An active native library call
must finish before the source can reach the instruction boundary.

The source and receiver use the same little-endian 64-bit native-cell Dis
layout. Snapshot data has no 8 MiB ceiling. Available memory and the usual Dis
parser bounds determine the supported sizes. The receiver reads DVMCONT1
through DVMCONT5. Newly captured DVMCONT5 graphs carry guest PIDs, each job's
last issued PID, optional individual descriptor views and the optional
inherited diagnostic scope. Native presentation I/O uses the scoped grant for that cut.
See [migration-move](MIGRATION-MOVE.md#use-an-independent-migration-mount)
for the two connections required to retain the original FlashVM port.

A caught exception can move at an instruction boundary inside its handler,
after Dis has installed the exception value and unwound the stack. A debugger
stop before exception delivery still requires choosing whether to continue
to the handler. In-flight native RPC calls and separately forked namespaces
remain outside the snapshot profile.
