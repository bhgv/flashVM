# Limboscript.debugrecv

[Русский](LIMBOSCRIPT-DEBUGRECV.ru.md) · [Commands](LIMBOSCRIPT-DEBUGCMD.md) · [Change streams](debugger/debug-events.md)

`debugrecv: fn(key: string, after: big, timeout: int): big;`

Load the native `Limboscript` module, declared in [limboscript.m](../module/limboscript.m).
Use the private key from [rundebug](LIMBOSCRIPT-RUNDEBUG.md) to wait for a change
without reading the target state repeatedly.

| Argument | Meaning |
| --- | --- |
| key | Private launch key (32 hex digits). |
| after | Last observed positive revision; zero requests the initial revision. |
| timeout | Milliseconds: -1 indefinite, 0 check once, positive one monotonic deadline. |

Positive return is the current revision, -1 is timeout, zero is closure,
invalid arguments/key, cancellation or failure. Changes may be coalesced.
Take the initial cursor, inspect the target, then wait using that cursor;
an intervening change is not lost. Readers do not consume each other's
revisions. Cancellation and retiring the scope wake an indefinite wait.
No guest pointers cross the native wait; the caller leaves heap admission
while blocked. The retired key cannot be reused for a replacement run.

```limbo
cursor := runner->debugrecv(key, big 0, 0);
while (cursor > big 0) {
    snapshot := runner->debugcmd(key, command);
    # Process the copied snapshot before waiting again.
    cursor = runner->debugrecv(key, cursor, -1);
}
```

[Implementation](debugger/local_events.c) · [Local debugger test](../../ide/dis/tests/limbo_local_debug.b)
