# DisVM continuation transfer reference

[Русский](MIGRATION.ru.md) · [Runnable example](../examples/live-migration/README.md) · [Private debugger](DEBUGGER.md)

## Source commands

The source uses `--native-spawn --migration-source` and an explicitly enabled
private debugger transport. The opt-in retains the exact bytes parsed for its
loaded modules and tracks native address-producing instructions.

| Command | Result |
| --- | --- |
| `pause PID` | Request a retained instruction boundary. |
| `engine PID interpreter` | Select the interpreter once the source is retained. |
| `migration-frame PID INDEX` | Read the frame, original instruction index, module-instance index and source image size. Index zero selects the innermost frame. |
| `migration-code PID INDEX OFFSET COUNT` | Read up to 1024 exact code bytes as hex. |
| `migration-state PID` | Capture one continuation and return its total byte count and stop sequence. |
| `migration-state PID OFFSET COUNT` | Read up to 1024 snapshot bytes with the same sequence. |
| `migration-retire PID SEQUENCE` | Retire the source only if the given snapshot is still retained. Use after the destination acknowledges preparation. |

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
| `array of byte "disvm-transfer-commit"` | After source retirement, publish one new dedicated resident. The command completes with the result of the resumed program. |

The receiver recognizes commit once per slot and accepts it only from the
caller that prepared it. The controller owns source fencing. Confirm
retirement before commit and query the receiver if the transport is lost
after commit. The prepared state lives for the receiving session, so losing
the session before commit can lose the continuation once the source has
retired.

The new resident executes its first instruction in the interpreter and
then follows the destination's engine configuration. Its private VFS exposes
the original code under `/programs/NAME.dis`. For code-only preparation,
upload a plain `.dis` image and call `Vfsnative.run`. That returns after
parsing without creating a resident.

## Supported state

The current profile covers one retained resident, one Dis module instance and
up to 128 complete local frames. It supports module data and scalars, strings,
owned arrays, records, aliases and cycles, and the native `$Sys` import.
The source and recipient use the same little-endian 64-bit native-cell Dis
layout. Snapshot data has no 8 MiB ceiling. The ordinary Dis image parser
and available memory bound the input.

The format carries logical PC and type ordinals, region-relative return
destinations and managed object IDs. It rebuilds fresh frame and extent links
on the destination. The receiving host supplies VFS and numbered descriptors
through its existing launch context. Live references to FD objects, sockets,
channels, remote modules, FlashVM capabilities, array views, exception
continuations and multi-resident state are outside this snapshot profile.
The source refuses unsupported state before a controller can retire it.
