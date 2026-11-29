# Cell.view

[Русский](view.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L169) · [Implementation](../../limbo/styxnamed_table.b#L10)

```limbo
view: fn(cell: self ref Cell): ref Table;
```

Open a Table view over the borrowed live `cell`. The view owns a new fid, or raises if attachment fails. It retains any inherited path under the original cell's path rules. Close the old Cell independently. Reading a field waits for the current shared frame.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

```limbo
cell := root.view();
```
