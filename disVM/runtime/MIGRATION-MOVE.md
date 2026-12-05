# migration-move

[Русский](MIGRATION-MOVE.ru.md) · [Continuation reference](MIGRATION.md) · [Runnable examples](../examples/live-migration/README.md)

```text
migration-freeze PID
migration-state PID
migration-move PID SEQUENCE NAME.dis
migration-progress 0
```

These are private debugger commands. The source must already run with
`--native-spawn --migration-source` under `--styx-mount-fd` or another
bidirectional mount. The peer must reserve `NAME.dis` with
`--persistent --receive-for-transfer` on its delegated carrier.

`PID` is the Dis job root from the current debugger session. `migration-freeze`
requests a stop from every resident. When it returns `ready=true`, request
`migration-state` to capture a coherent snapshot. `SEQUENCE` is the sequence
number returned by that command. `NAME.dis` is a reserved filename relative
to the mounted peer's program directory.

`migration-move` returns immediately after scheduling the native transfer. It
keeps the existing Styx context and its open handles alive. It uploads the
data, waits for preparation, confirms the exact frozen group is still parked,
retires the group, and commits the receiver. It keeps the original descriptor
and variable grants alive during the receiver's execution.

Read `migration-progress 0` for `uploading`, `preparing`, `retiring`,
`committing`, or a final outcome. A phase ending in `refused` means the
controller has not fenced the source. `destination-failed` means the owner
reported a failure after the source retired. `uncertain` requires checking
the receiver. `completed` means the receiver reported successful completion.
The reported result is briefly available after the receiver finishes.

The tool [migrate.py](../examples/live-migration/migrate.py) coordinates these
commands with its `--mounted` option. The [runtime implementation](migration/mounted.c)
reuses the existing program-scope caller binding and `styxdisupload`.
