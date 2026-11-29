# Table.selectindex

[Русский](table_selectindex.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L83) · [Implementation](../../limbo/styxnamed_table.b#L41)

```limbo
selectindex: fn(table: self ref Table, index: int): ref Table;
```

Extend the borrowed view with a nonnegative `int` index. The result holds the same lease and does no I/O. Negative indices or paths exceeding 32 keys raise. Bounds of the selected node are evaluated when reading or writing.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

```limbo
entry := cell[2];
```
