# Table.val

[Русский](table_val.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L128) · [Implementation](../../limbo/styxnamed_table.b#L97)

```limbo
val: fn(table: self ref Table): ref Styxvalue->Value;
```

Read the currently selected value into a new owned `Styxvalue->Value`. A container yields a copied reachable graph. A missing terminal field yields Undefinedval. Closed leases, missing intermediate containers and I/O failures raise.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

Reads may block. Invalid paths, a closed lease or I/O failure raise. Serialize operations on the shared fid.

```limbo
snapshot := entry.val();
```
