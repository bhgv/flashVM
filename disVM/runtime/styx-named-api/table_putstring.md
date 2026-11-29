# Table.putstring

[Русский](table_putstring.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L119) · [Implementation](../../limbo/styxnamed_table.b#L206)

```limbo
putstring: fn(table: self ref Table, value: string): string;
```

Write a borrowed Limbo `string` as counted UTF-8 and return the argument after confirmation. This is the operation used for a `string` assigned to a selected member.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

The write may block and reject invalid data or paths. Confirmed conflicts permit retries on a fresh revision. Transport failure after submission can leave the result uncertain. Serialize operations on the shared fid.

```limbo
cell.label = "ready";
```
