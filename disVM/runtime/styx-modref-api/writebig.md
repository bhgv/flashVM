# Styxmodref.Cell.writebig

[Русский](writebig.ru.md)

[Reference guide](../STYX-MODULE-REFS.md) · [Declaration](../../module/styxmodref.m#L27) · [Implementation](../../limbo/styxmodref.b#L170)

```limbo
writebig: fn(cell: self ref Cell, value: big);
```

Replace the original `big` with `value`. Requires a writable lease. A successful call confirms one write. Include `sys.m` and `styxmodref.m`, then load
[Styxmodref](init.md). Pass a live `cell` of kind `Styxmodref->Big`
from [adopt](adopt.md) or [typed capture](capturetyped.md).
Uses all 64 signed bits, including values outside the exact range of an AS Number.

The operation can wait for the owner and borrows the Cell. Serialize
operations on each positioned Cell. A closed or mismatched Cell,
revocation, a refusal, malformed data or transport failure raises an
exception. If a sent write loses acknowledgement, the remote value may already have changed.

```limbo
cell.writebig(big 9007199254740993);
cell.close(); # Release the handle when this owner no longer uses it.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) ·
[Cell.readbig](readbig.md) · [Cell.close](close.md)
