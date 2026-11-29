# Styxmodref.Cell.writestring

[Русский](writestring.ru.md)

[Reference guide](../STYX-MODULE-REFS.md) · [Declaration](../../module/styxmodref.m#L32) · [Implementation](../../limbo/styxmodref.b#L199)

```limbo
writestring: fn(cell: self ref Cell, value: string);
```

Replace the original `string` with `value`. Requires a writable lease. A successful call confirms one write. Include `sys.m` and `styxmodref.m`, then load
[Styxmodref](init.md). Pass a live `cell` of kind `Styxmodref->String`
from [adopt](adopt.md) or [typed capture](capturetyped.md).
Supports nil and strings of up to 1024 UTF-8 bytes. The transmitted byte count must match the complete text.

The operation can wait for the owner and borrows the Cell. Serialize
operations on each positioned Cell. A closed or mismatched Cell,
revocation, a refusal, malformed data or transport failure raises an
exception. If a sent write loses acknowledgement, the remote value may already have changed.

```limbo
cell.writestring("готово");
cell.close(); # Release the handle when this owner no longer uses it.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md) ·
[Cell.readstring](readstring.md) · [Cell.close](close.md)
