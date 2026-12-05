# migration-move

[Русский](MIGRATION-MOVE.ru.md) · [Continuation reference](MIGRATION.md) · [Runnable examples](../examples/live-migration/README.md)

```text
migration-freeze PID
migration-state PID
migration-move PID SEQUENCE NAME.dis [STOP_SECONDS]
migration-progress 0
```

These are private debugger commands. Use `--native-spawn --migration-source`
under `--styx-mount-fd` or another bidirectional mount. A hosted receiver can
also become a source on its own selected `--migration-at` mount. The next
peer must reserve `NAME.dis` with
`--persistent --receive-for-transfer` on its delegated carrier.

`PID` is the Dis job root from the current debugger session. `migration-freeze`
requests a stop from every resident. When it returns `ready=true`, request
`migration-state` to capture a coherent snapshot. `SEQUENCE` is the sequence
number returned by that command. `NAME.dis` is a reserved filename relative
to the mounted peer's program directory. Set `STOP_SECONDS` to request a
receiver-side shutdown when the Styx session closes. Omit it for independent
execution on the receiver.

`migration-move` returns immediately after scheduling the native transfer. It
keeps the existing Styx context and its open handles alive. It uploads the
snapshot, waits for preparation, and authorizes the receiver while the exact
source group is still paused. The source owners retire once the receiver
confirms activation. The original descriptor and variable grants remain
available during the receiver's execution.

| Phase | Meaning |
| --- | --- |
| `uploading`, `preparing` | Sending the snapshot and preparing the destination. |
| `committing` | The source is paused and the receiver is deciding activation. |
| `retiring`, `waiting` | The receiver has confirmed activation. The source withdraws and waits for the destination's exit. |
| `*-refused`, `refused` | The source remains available at its retained stop. |
| `held` | Activation was not confirmed after the receiver claimed permission. The original stop and its resources remain in memory. |
| `uncertain` | Activation was confirmed, but the eventual exit result is unknown. |
| `completed`, `destination-failed` | Confirmed final execution result. It remains readable briefly after the destination finishes. |

The tool [migrate.py](../examples/live-migration/migrate.py) coordinates these
commands with its `--mounted` option. The [runtime implementation](migration/mounted.c)
reuses the existing program-scope caller binding and `styxdisupload`.

## Interrupted transfer

The receiver must consume its one-use permission before activating. If
the connection fails while that permission is still unclaimed, the source
revokes it atomically, releases the migration lock and keeps the original
residents paused. The debugger can resume them using their ordinary
`continue PID` commands. A confirmed activation refusal also releases the lock.
If the receiver claimed permission and the acknowledgment was lost, `held`
keeps the original residents stopped to prevent simultaneous execution.
The source can confirm admission again while the same Styx session is live.
Determining where the job ran after losing that session requires the
destination's status. All retained state in this protocol lives in RAM.

## Receiver lifetime after disconnect

An admitted job keeps running in the receiving DisVM by default. Pass
`--stop-after-disconnect SECONDS` to [migrate.py](../examples/live-migration/migrate.py)
with `--mounted NAME.dis` to change this run. The driver puts the number
in the existing preparation record, using ordinary Styx file I/O. It accepts
whole seconds from 0 through 4294967295. Zero requests shutdown as soon as the
receiver detects closure. A larger value starts a monotonic timer at session
closure. The receiver requests shutdown of the group and any children it has
spawned during the run. Normal retirement of the group ends the timer early.

The session releases its upload once its fids and preparation references are
closed. The running job owns a mount of the original executable until its
namespace is released. It can keep using its local VFS resources. Resources
served over the closed connection are subject to ordinary Styx I/O errors.
The receiver applies this policy after admission. The source still uses the
one-time permission and activation confirmation to decide whether it can
resume locally.

## Use an independent migration mount

By default, the transfer uses the primary bidirectional mount. If that mount
serves an application peer such as a FlashVM player, provide another connected
stream to the DisVM receiver. Mount it at a distinct path with
`--library-bidir-fd FD --library-at PATH` and select that path with
`--migration-at PATH` after the dependency options. Use the same `NAME.dis`
reserved by the receiver when calling `migration-move`.

The source keeps the primary carrier available until the receiver finishes.
The receiver can use the original VFS nodes the program captured as
`Vfsexport.Root` grants. The [two-mount example](../examples/live-migration/README.md#preserve-a-flashvm-vfs-grant)
reopens the original player's state node after the move.

An attached `$Unibus` presentation port also uses this two-mount setup.
Preparation opens a pair of private files in the exact caller grant. After
source retirement the controller relays frames between those files and the
original player. Keep both connections and the source controller running as
long as the restored application uses that port. The receiver opens its
original channels from the snapshot. Its application code can continue using
them without calling `$Unibus.attach` again.

[The live terminal example](../examples/live-migration/README.md#keep-the-open-flashvm-terminal)
checks a pending reply and new traffic. To move it again, start the first
receiver with a separate outgoing bidirectional mount and select it using
`--migration-at PATH` after the dependency options. Its hosted listener and
the earlier controllers stay live and forward their original channels until
the last destination finishes. Open mixed `$Unibus.rpc*` ports still prevent a
snapshot.
