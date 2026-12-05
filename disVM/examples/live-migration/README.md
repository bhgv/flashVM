# Prepare the code of a running Dis program for transfer

[Русский](README.ru.md) · [Retained debugger](../../runtime/DEBUGGER.md) · [DisVM RAM upload](../ram-launch/README.md)

The source stops one Dis process before an original instruction, selects its
interpreter and reads the exact bytes that the VM parsed. The receiver uses
the Styx RAM upload and prepares the module before process creation.

## Run the example

From the repository root, with the packaged runtime and Limbo compiler:

```sh
python3 disVM/runtime/test_migration_source.py /path/to/disvm /path/to/limbo-native disVM/upstream/module
```

[`source.b`](source.b) keeps a nested frame live. The test pauses it, switches
engines, deletes the original file and compares the captured bytes with the
original image. The test sends those bytes to a second DisVM over a delegated
TCP stream while the source stays paused. [`stage.b`](stage.b) submits two VFS
requests and checks both acknowledgements.

## Source control

Start the source with `--migration-source` and an explicit private debugger.
The option retains a native copy of each successfully parsed regular Dis image.
An unavailable copy is reported when requested. A copy retires with its module.

| Private debugger command | Effect |
| --- | --- |
| `pause PID` | Request a retained stop |
| `engine PID interpreter` | Force this resident's following original instructions through the interpreter |
| `migration-frame PID INDEX` | Return sequence, frame and module-instance indices, original next or caller return PC, and frame/image sizes |
| `migration-code PID INDEX OFFSET COUNT` | Copy up to 1024 exact image bytes as hex |
| `engine PID auto` | Restore the resident's default engine policy |

`engine` requires a retained original Dis instruction. The frame and image
queries also require interpreter policy and the startup opt-in. Frame index
zero selects the current frame. The module-instance ID is the first frame
using that instance at this stop. Discard a multi-part read if its sequence
changes. `status.last_engine` is the preceding completed opcode's engine
(interpreter 0, JIT 1, translated 2, unavailable -1).

## Receiver preparation

```sh
disvm --styx-serve-fd 3 --persistent --receive-for-transfer source.dis -- --native-spawn owner.dis
disvm --styx-mount-fd 3 --upload ./captured.dis source.dis -- --native-spawn stage.dis
```

`Vfsnative.run("/peer/programs/source.dis")` on this slot returns `1` after
the receiver retains a parsed module. There is no process creation on this
route. The listener releases the module when the session ends. Repeated
preparation of this immutable image is idempotent.

## Continuation work

Managed data, reconstructed stack and activation from the captured PC are
pending. Dis GC maps mark strong references, but they do not describe all
interior pointers or the return destination into a caller frame. A complete
continuation needs typed object and frame IDs with offsets, preserves aliases
and cycles, and resolves resources through existing capability transports.
The receiver must validate and install this state before publishing a new
resident. The final handoff needs a transaction status so a lost reply cannot
leave two running copies.

[Source inspector](../../runtime/debugger/migration_source.c) · [Receiver](../../runtime/vfs/launch/hosted.c)
