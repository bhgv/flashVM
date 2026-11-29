# Table.putvalue

[Русский](table_putvalue.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L95) · [Implementation](../../limbo/styxnamed_table.b#L150)

```limbo
putvalue: fn(table: self ref Table, value: ref Styxvalue->Value);
```

Write the borrowed tagged `value`. The caller retains its value. A selected member uses a revision-checked root commit. A root view performs full replacement. An invalid graph, closed lease or I/O failure raises. The operation has no returned value.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

The write may block and reject invalid data or paths. Confirmed conflicts permit retries on a fresh revision. Transport failure after submission can leave the result uncertain. Serialize operations on the shared fid.

```limbo
entry.putvalue(ref Value.Logical(1));
```
