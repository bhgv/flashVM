# Table.asreal

[Русский](table_asreal.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L103) · [Implementation](../../limbo/styxnamed_table.b#L168)

```limbo
asreal: fn(table: self ref Table): real;
```

Read the current Number as an IEEE binary64 `real`. Other value kinds raise. Use an explicit `real` conversion or assign to a `real` destination.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

Reads may block. Invalid paths, a closed lease or I/O failure raise. Serialize operations on the shared fid.

```limbo
n := real entry;
```
