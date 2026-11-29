# Table.selectbig

[Русский](table_selectbig.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L87) · [Implementation](../../limbo/styxnamed_table.b#L53)

```limbo
selectbig: fn(table: self ref Table, index: big): ref Table;
```

Extend the borrowed Table view by a numeric `big` key in 0 through 4,294,967,294. The result retains the same lease without I/O. An invalid key or a path exceeding 32 keys raises. Array growth has a smaller upper bound on the supported write index.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

```limbo
entry := cell[big 4294967294];
```
