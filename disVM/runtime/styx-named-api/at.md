# Cell.at

[Русский](at.ru.md) · [Declaration](../../module/styxnamed.m#L165) · [Implementation](../../limbo/styxnamed_path_wire.b#L148)

Open an independent live path lease relative to this cell.

```limbo
Cell.at: fn(cell: self ref Cell, keys: array of string): ref Cell;
```

Load `styxnamed.dis` and call `init()`. Supply a live borrowed `cell` and a
nonempty array of `keys`. The keys extend the existing path. The full
descriptor allows up to 32 keys and 65,536 bytes. Canonical decimal
indices select numeric slots. Names are encoded as UTF-8.

The result owns a separate fid and remains usable after the original
lease closes. Release it with `close()`. This call waits for root
attachment and raises on invalid input, a closed cell or transport
failure. Reads and writes validate the graph shape. Serialize
`getvalue()` and `setvalue()` on each fid.

```limbo
entry := cell.at(array[] of {"items", "2"}); # Independent lease for the index.
before := entry.getvalue(); # Read its current value.
entry.close(); # Retire only the new lease.
```

[Cell.getvalue](getvalue.md) · [Cell.setvalue](setvalue.md) · [AS and Limbo](../../../flashVM/doc/STYX_RPC_NAMED_PATH_REFS.md)

Use [Table.capture](table_capture.md) for explicit key types on a hybrid table.
