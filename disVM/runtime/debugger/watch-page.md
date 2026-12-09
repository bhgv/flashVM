# watch-page

[Русский](watch-page.ru.md)

Use the native Dis debugger's private command stream to copy the next
indices of a declared array or slice at a retained stop. The in-process
debugger uses the same command within its own run.

```text
@SESSION watch-page PID FRAME STEPS START PATH
```

| Argument | Meaning |
| --- | --- |
| `SESSION` | Current token from `hello 0`. |
| `PID` | Selected Dis resident. |
| `FRAME` | Zero-based stopped stack frame. |
| `STEPS` | Exact instruction counter at the retained stop. |
| `START` | Zero-based index in the array or slice, from 0 through the last valid index. |
| `PATH` | From one through nine slash-separated hex-encoded names or indices, beginning at a unique declared local or parameter. |

For example, read `samples[32]` and following elements in frame 0 of
resident 7 at instruction count 120. Replace `SESSION` with the actual token.

```text
@SESSION watch-page 7 0 120 32 73616d706c6573
```

A successful reply contains `ok`, `steps`, `next`, `exact` and `graph`.
`next` is the index for the subsequent request, or zero at the end.
One reply visits up to eight indices. Each row uses the same format as
`watch`. The array's direct children use parent `f0` and carry their
absolute indices in that array or slice. Object numbers identify shared
references within this reply. `exact` indicates that the visited indices
were represented. Nested detail is bounded by the response budget.

The matching `.sbl` supplies the declarations. The debugger checks them
against the native layout while guarding the incoming references and range.
Contention returns `busy`. A stale stop, invalid path or unavailable range
returns an error. Copying leaves the target paused.

[Implementation](watch_page.inc) · [Edit a copied value](watch-edit.md) · [IDE Watch](../../../ide/DEBUGGER.md#watch)
