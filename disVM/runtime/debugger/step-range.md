# Step over a source interval

[Русский](step-range.ru.md) · [DisVM debugger](../DEBUGGER.md)

Send `@SESSION step PID PC END STEPS` or `@SESSION next PID PC END STEPS`.
`PID` is the selected resident. `PC` is its current original Dis instruction
index at a retained instruction boundary. `END` is the exclusive end of the
contiguous interval for this source line. `STEPS` is the instruction count from
that retained snapshot. Use decimal values. The native supervisor rejects a
running, faulted, or stale stop and out-of-range coordinates.

The owner skips forward instructions in the interval while it stays in the
original frame and module. `next` also steps through called frames. A backward
edge, explicit breakpoint, or fault can stop sooner. A successful response
acknowledges admission. Use `status PID` to confirm the following stop.
The shorter `step PID` and `next PID` forms retain instruction-level stepping.

[Command admission](step_protocol.inc) · [Owner checkpoint](step_checks.inc) · [IDE controls](../../../ide/DEBUGGER.md#navigate-limbo-source)
