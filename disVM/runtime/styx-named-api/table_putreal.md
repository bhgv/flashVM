# Table.putreal

[Русский](table_putreal.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L119) · [Implementation](../../limbo/styxnamed_table.b#L203)

```limbo
putreal: fn(table: self ref Table, value: real): real;
```

Write the borrowed binary64 `real` and return the argument on confirmation. This is the operation used for a `real` assigned to a selected member.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

The write may block and reject invalid data or paths. Confirmed conflicts permit retries on a fresh revision. Transport failure after submission can leave the result uncertain. Serialize operations on the shared fid.

```limbo
cell.items[2] = 1.5;
```
