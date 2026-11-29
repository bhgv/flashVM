# Table.selectname

[Русский](table_selectname.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L79) · [Implementation](../../limbo/styxnamed_table.b#L39)

```limbo
selectname: fn(table: self ref Table, name: string): ref Table;
```

Extend the borrowed Table view by the counted string `name`. The new view retains the same lease and does no I/O. On a hybrid table, the name is always a text key. On plain Arrays and Objects a canonical decimal name selects an index. A path exceeding 32 keys raises.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

```limbo
items := cell["items"];
```
