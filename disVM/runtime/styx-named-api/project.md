# Styxnamed.project

[Русский](project.ru.md) · [Named values](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_projection.b)

```limbo
project: fn(message: ref Message): ref Table;
```

Include `sys.m` and `styxnamed.m`. Load and initialize Styxnamed and import `Table` from that loaded module to enable ordinary selectors. Pass a non-nil `Message.Structure`, `Message.Modref`, `Message.Shared` or `Message.Data`. For example, use [unpack](unpack.md) on bytes read from a typed carrier.

The returned Table and its descendants share a view of the copied graph and refer to the original opened attachments. Select fields with `view.field` and numeric keys with `view[index]`. A live native scalar uses its exact type, Qid and access mode. A shared graph attachment can be followed below its original root. A copied member can be read as a snapshot. A write without a live target raises an exception.

Closing a structured view closes its descendant views and drops their borrows. The original message and its handles remain usable. A root `Message.Shared` opens a dedicated view lease. Retain the source live handles during access. A foreign or withdrawn publication can fail on first access. Serialize reads, writes and close on each view family.

```limbo
Table, RecordMessage: import named;
view: ref Table;
pick decoded := input.recv() {
Typed => view = named->project(decoded.message);
* => raise "expected structured data";
}
current: big;
current = view.data[0];        # Exact signed 64-bit read.
view.data[0] = current+big 1;  # Update at the original owner.
view.close();                 # Drop all views in this family.
```

[Table.asbig](table_asbig.md) · [Table.putbig](table_putbig.md) · [Running paired example](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)

Attached members are indexed by their containing graph node and own key. Any route to that node reaches the same live member. A duplicate capability placement on one own slot, even if expressed through two different graph paths, is rejected.
