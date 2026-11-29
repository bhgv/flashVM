# Cell.commit

[Русский](commit.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m#L153) · [Implementation](../../limbo/styxnamed_cell_value.b#L46)

Replace a shared value under the revision returned by `Cell.sample`.

```limbo
Cell.commit: fn(cell: self ref Cell, revision, value: array of byte): int;
```

Include `sys.m` and `styxnamed.m`. Use a live `cell` from the initialized
`styxnamed.dis` module. Pass the unchanged eight-byte `revision` for this
cell and a borrowed `value` containing one complete tagged value frame
of at most 65,536 bytes. The arguments remain owned by the caller.

The result is 1 when the complete replacement is confirmed, or 0 when a
different revision is already current. A conflict preserves the current
value. Take a new sample before applying another edit.

The call blocks until the result. Invalid input, a closed lease or failed
I/O raises an exception. A disconnect after submission can leave the
outcome uncertain. Inspect the cell before retrying. Serialize calls that
share one `Cell` fid.

This operation requires a root lease. Use getvalue and setvalue on a projected lease. [Cell.at](at.md)

```limbo
(revision, frame) := cell.sample(); # Keep the revision used for the update.
flag := values->encode(ref Value.Logical(1)); # Construct the complete replacement.
applied := cell.commit(revision, flag); # Zero means another writer won first.
```

[Cell.sample](sample.md) · [Paired example](../../../lib/styxrpc/tests/flashvm/named_members.b)
