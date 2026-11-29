# Styxmodref.Cell.readbig

[Русский](readbig.ru.md)

[Reference guide](../STYX-MODULE-REFS.md) · [Declaration](../../module/styxmodref.m#L26) · [Implementation](../../limbo/styxmodref.b#L158)

```limbo
readbig: fn(cell: self ref Cell): big;
```

Return the current `big` of the issuing export. A read-only lease is sufficient. Include `sys.m` and `styxmodref.m`, then load
[Styxmodref](init.md). Pass a live `cell` of kind `Styxmodref->Big`
from [adopt](adopt.md) or [typed capture](capturetyped.md).
Uses all 64 signed bits, including values outside the exact range of an AS Number.

The operation can wait for the owner and borrows the Cell. Serialize
operations on each positioned Cell. A closed or mismatched Cell,
revocation, a refusal, malformed data or transport failure raises an
exception.

```limbo
current := cell.readbig();
cell.close(); # Release the handle when this owner no longer uses it.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) ·
[Cell.writebig](writebig.md) · [Cell.close](close.md)
