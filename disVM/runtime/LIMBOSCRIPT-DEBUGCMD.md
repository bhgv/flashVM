# Limboscript.debugcmd

[Русский](LIMBOSCRIPT-DEBUGCMD.ru.md) · [Start a local debug run](LIMBOSCRIPT-RUNDEBUG.md)

`debugcmd: fn(key, command: string): string;`

Use the private session key returned by `rundebug`. Send an ASCII debugger
command of fewer than 1,152 bytes. The JSON result ends in a newline and
is bounded to 4,095 bytes. An empty result means an invalid call.

```limbo
hello := runner->debugcmd(key, "hello 0");
```

Read the session token from `hello`. Prefix subsequent commands with
`@TOKEN `, for example `@TOKEN status PID`. Only residents of that
local run are available for inspection and control. `stop-job 0` uses the
private key directly, requests termination of the run and releases its
copied catalog. Call from a resident with access to the key. Commands return
copied snapshots and pause, step and termination are acknowledged separately
from their completion at an instruction boundary.

[Wait for a change](LIMBOSCRIPT-DEBUGRECV.md) instead of polling snapshots.
