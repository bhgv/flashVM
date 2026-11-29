# Cell.sample

[Русский](sample.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m#L149) · [Implementation](../../limbo/styxnamed_cell_value.b#L23)

Read the current revision and full value of the borrowed live `cell`.

```limbo
Cell.sample: fn(cell: self ref Cell): (array of byte, array of byte);
```

Include `sys.m` and `styxnamed.m`, load `styxnamed.dis` and call `init()`.
Call `cell.sample()` with an open lease. The first result is an eight-byte
opaque revision and the second is the complete tagged frame, up to 65,536
bytes. Both slices retain the returned buffer. Keep the revision unchanged
for `Cell.commit`. Use `Styxvalue.decode` for the frame. The snapshot is
coherent even if the live cell subsequently changes.

The call blocks for the reply and raises on I/O error, invalid framing or
a closed cell. Serialize operations on a single `Cell`. Other leases may
read and write independently.

This operation requires a root lease. Use getvalue and setvalue on a projected lease. [Cell.at](at.md)

```limbo
(revision, frame) := cell.sample(); # Sample both from the same cell state.
value := values->decode(frame);    # Decode the detached value.
```

[Cell.commit](commit.md) · [Paired example](../../../lib/styxrpc/tests/flashvm/named_members.b)
