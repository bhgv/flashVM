# Dis debugger task roster

[Русский](tasks.ru.md) · [DisVM debugger](../DEBUGGER.md)

Send `@SESSION tasks SELECTED` on the authenticated debugger connection. The
supervisor announces support with `tasks: true` in its `hello 0` reply.
`SELECTED` is a decimal resident PID, or `0` if the controller has no selection.
For example, `@SESSION tasks 14` reserves space for resident 14 if it is live.
The command observes the registry. Run controls and stack reads use separate
commands addressed to the exact resident PID.

| JSON field | Meaning |
| --- | --- |
| `tasks` | Up to 64 `PID:STATE;` records. States are `r` running, `p` pause requested, `s` retained, and `t` stepping. |
| `first` | Smallest live PID, or zero when the roster is empty. |
| `busy` | Number of live residents in state `p`, `s` or `t` across the full registry. |
| `partial` | `true` when the bounded output omits live residents. Use `list AFTERPID` for further enumeration. |

The supervisor holds the registry lock and samples each resident under its own
lock. States may change between samples. Clients can reread on [change notifications](debug-events.md).
The JSON response contains copied fields and can be retained after the request.

[Implementation](tasks.inc) · [IDE task and frame selection](../../../ide/DEBUGGER.md#watch)
