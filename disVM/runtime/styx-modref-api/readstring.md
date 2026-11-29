# Styxmodref.Cell.readstring

[Русский](readstring.ru.md)

[Reference guide](../STYX-MODULE-REFS.md) · [Declaration](../../module/styxmodref.m#L31) · [Implementation](../../limbo/styxmodref.b#L182)

```limbo
readstring: fn(cell: self ref Cell): string;
```

Return the current `string` of the issuing export. A read-only lease is sufficient. Include `sys.m` and `styxmodref.m`, then load
[Styxmodref](init.md). Pass a live `cell` of kind `Styxmodref->String`
from [adopt](adopt.md) or [typed capture](capturetyped.md).
Supports nil and strings of up to 1024 UTF-8 bytes. The transmitted byte count must match the complete text.

The operation can wait for the owner and borrows the Cell. Serialize
operations on each positioned Cell. A closed or mismatched Cell,
revocation, a refusal, malformed data or transport failure raises an
exception.

```limbo
current := cell.readstring();
cell.close(); # Release the handle when this owner no longer uses it.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) ·
[Cell.writestring](writestring.md) · [Cell.close](close.md)
