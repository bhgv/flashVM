# watch-edit

[Русский](watch-edit.ru.md)

The native Dis debugger accepts this command on a private session endpoint.
An in-process debugger can address its own run through the same command.

```text
@SESSION watch-edit PID FRAME STEPS PATH OLDHEX NEWHEX
```

| Argument | Meaning |
| --- | --- |
| `SESSION` | Current token returned by `hello 0`. |
| `PID` | Selected Dis resident. |
| `FRAME` | Zero-based stopped stack frame. |
| `STEPS` | Exact instruction counter reported by the selected stop. |
| `PATH` | Up to nine slash-separated hex-encoded names or array indices. |
| `OLDHEX` | Hex bytes of the copied scalar's value. For a string, prepend `73` to the exact UTF-8 hex. |
| `NEWHEX` | Hex bytes of the replacement number, up to 48 bytes. For a string, prepend `73` to up to 40 bytes of printable UTF-8 encoded as hex. |

The path starts with an unambiguous declared local or parameter. It can
follow named fields, tuple members, list `head` and `tail`, or indices of arrays and slices.
The runtime uses the matching `.sbl` to resolve declarations and checks the
native frame and heap layouts before touching storage. It applies the edit
only while the stop is retained, the incoming references are guarded and
the copied value still matches. There are no method calls during resolution.

For example, the following replaces `state.count` from `0x2a` with decimal
`99` at instruction count 120 in frame 0 of resident 7. Use the actual
session token in place of `SESSION`.

```text
@SESSION watch-edit 7 0 120 7374617465/636f756e74 30783261 3939
```

The reply is `{"ok":true}` when the bytes were written. A stale stop,
contended field, unavailable layout, mismatched copied value or invalid
input returns `{"ok":false,"error":"..."}`. The resident stays paused.
Writable values are `byte`, `int`, `big`, finite `real` and a `string` that
fits completely in the copied preview. A string replacement updates its
declared slot. It can be empty, represented by just `73`. Read the updated
value with `watch PID FRAME` or [`watch-page`](watch-page.md).

[Implementation](watch_edit.inc) · [Watch in the IDE](../../../ide/DEBUGGER.md#watch)
