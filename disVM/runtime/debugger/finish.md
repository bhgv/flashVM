# finish

[Русский](finish.ru.md) · [Retained continuation debugger](../DEBUGGER.md)

Send `@SESSION finish PID` over the private debugger socket or descriptor
pair. Use the token returned by `hello 0` and the decimal PID of a resident
currently retained at an instruction boundary.

The owner resumes and requests a pause at the first Dis instruction boundary
outside the selected frame and its callees. A breakpoint or a fault may stop
earlier. From the outermost frame, the resident may exit before another pause.
The reply acknowledges admission. Query `status PID` to observe the new stop.
A running resident, a fault stop, or a stale session refuses the command.

The command does not move frames between threads. The source owner executes
its original continuation and keeps the selected frame rooted while it exists.

[Implementation](protocol.c) · [IDE controls](../../../ide/DEBUGGER.md#navigate-limbo-source)
