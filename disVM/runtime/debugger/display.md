# display

[Русский](display.ru.md) · [Retained continuation debugger](../DEBUGGER.md)

Send `@SESSION display PID pause` or `@SESSION display PID start` over the
private debugger transport. `SESSION` comes from `hello 0`, which also reports
`display:true` when the mounted launch delegated its paired player with
`--debug-display`. `PID` is a live resident's decimal PID in that session.

The helper writes the exact clock command to a fresh `.state` fid of that
paired player. Pause parks frame ticks. Start resumes scheduling for the
already loaded movie. The reply returns `ok:true` after the player accepts the
whole command. An unavailable player, an invalid command or a failed exchange
returns `ok:false`. A timeout can leave the outcome unknown.

The exchange uses one one-second monotonic deadline. It runs on the debugger
transport after releasing the resident registry, with no change to the Dis
pause gate. The launcher owns the player connection until the debugger
transport has retired. The IDE decides which clock command follows each stop.

[Implementation](../terminal_launch/debug_display.c) · [IDE setup](../../../ide/DEBUGGER.md#display-for-a-limbo-or-dis-target)
