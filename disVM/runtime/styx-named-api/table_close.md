# Table.close

[Русский](table_close.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L131) · [Implementation](../../limbo/styxnamed_table.b#L250)

```limbo
close: fn(table: self ref Table);
```

Close the fid shared by this view and views derived from the same `view()` call. Other view families and Cell leases retain their own fids. Repeated close is harmless. Serialize close with operations on its view family.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

```limbo
cell.close();
```

For a [structured projection](project.md), closing a view invalidates all selectors derived from it and drops references to the source message. The original message still owns its handles.
