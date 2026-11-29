# Table.asstring

[Русский](table_asstring.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L107) · [Implementation](../../limbo/styxnamed_table.b#L179)

```limbo
asstring: fn(table: self ref Table): string;
```

Read a counted String that round-trips through Limbo UTF-8. Other value kinds and unsupported text raise. The returned Limbo string belongs to the caller.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

Reads may block. Invalid paths, a closed lease or I/O failure raise. Serialize operations on the shared fid.

```limbo
s := string entry;
```
