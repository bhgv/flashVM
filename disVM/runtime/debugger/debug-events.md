# Debugger change notifications

[Русский](debug-events.ru.md) · [DisVM debugger](../DEBUGGER.md)

Start the target with `disvm --debug-fds CONTROL REPLIES --debug-events EVENTS --jit application.dis`.
`EVENTS` is a connected, inherited stream socket FD of at least 3. It must be
distinct from both command descriptors. DisVM owns a duplicate and closes the
inherited descriptor on successful startup. Invalid endpoints fail startup.
An authorized image restart preserves the connection.

`hello 0` reports `events: true` when the supervisor has the stream. Any byte
means the client should reread the registry or selected resident with `list`
or `status`. A single read can cover several changes. The owner sends without
waiting for space, so clients must use the current snapshot and may see only
the latest state. An event carries no PID, command result, or snapshot data.
EOF means the notification carrier closed. The command and reply streams keep
their existing framing and session token rules.

On Linux, pass the receiving end to the mounted IDE with `--fd-wait 10 FD` in
the descriptor grants before `--`. It appears at `/.fd/10`. The grant waits
for one readable chunk on that socket, and guest process cancellation interrupts
the wait. Use `--fd 8 FD` for commands and `--fd 9 FD` for replies, with their
usual nonblocking stream I/O. The IDE can also read a delegated blocking event
file at `/debug-target/events` when using the matching mounted command pair.
External Dis IDE attachment requires this stream. The IDE waits for its
notifications without periodic status reads; missing streams are refused and
EOF ends the attachment. No fallback to periodic polling is provided.
The in-process Dis debugger still needs its own notification interface.

[Transport implementation](pipe_transport.c) · [Two-process test](../../../ide/tests/check_attached_reload.py)
