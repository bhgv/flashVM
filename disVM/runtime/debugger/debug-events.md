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

Since 0.3180 the socket command frame and the pipe/socket reply each
use one 100 ms monotonic readiness deadline. Fragmented reads/writes and
interrupted waits consume the remaining deadline instead of a fixed number
of 25 ms attempts. The supervisor's separate shutdown FD interrupts this
wait; it is not consumed by an I/O operation. Idle command and event waits
remain indefinite, and a partial reply on a persistent pipe still closes
its output instead of reusing a truncated frame.

On Linux, pass the receiving end to the mounted IDE with `--fd-wait 10 FD` in
the descriptor grants before `--`. It appears at `/.fd/10`. The grant waits
for one readable chunk on that socket, and guest process cancellation interrupts
the wait. Use `--fd 8 FD` for commands and `--fd-wait 9 FD` for replies. The reply reader blocks until data or cancellation. The IDE can also read a delegated blocking event
file at `/debug-target/events` when using the matching mounted command pair.
External Dis IDE attachment requires this stream. The IDE waits for its
notifications without periodic status reads; missing streams are refused and
EOF ends the attachment. No fallback to periodic polling is provided.
## In-process debugger

`Limboscript.debugrecv(key: string, after: big, timeout: int): big` is a
scope-specific, cancellable wait. A positive result is the latest revision;
pass it as the next cursor. Cursor zero obtains the initial revision.
Timeout -1 waits without a deadline, zero checks once, and positive values
are a single monotonic deadline in milliseconds. -1 reports timeout; zero
reports a closed or invalid key, cancellation or failure. Concurrent readers
have independent cursors. Reload closes the previous key; another local
launch cannot wake this scope. Notifications contain no guest objects.

As of 0.3171, a ready revision and a zero-timeout check return directly
under the native registry lock, without creating a cancellation subscription
or retaining a wait record. Only a genuinely outstanding wait installs a
cancellable tap; it rechecks the revision under the lock before sleeping.
Invalid capabilities and absent cancellation scopes are rejected before
admission. Concurrent readers retain separate cursors; closing the scope
or requesting its native cancellation wakes the blocking reader without
periodic status traffic. [Native regression](../../tests/debug_local_events.c).

The desktop uses this call instead of its observation timer. The external
supervisor also waits on readiness and an explicit shutdown event rather
than periodically checking the command pipe.

Remote commands acknowledge admission; read the event stream and request
a fresh snapshot to observe a new stop. Root reload waits for a new native
entry or job-lifecycle revision with a single two-second bound for each
phase, not periodic inspection. Admission of the new root precedes breakpoint
restoration; retirement of the old job remains bounded.

[Transport implementation](pipe_transport.c) · [Two-process test](../../../ide/tests/check_attached_reload.py)

For the paired FlashVM player, see [deferred Styx notifications](../../../flashVM/doc/STYX_RPC_DEBUG.md#change-notifications).
