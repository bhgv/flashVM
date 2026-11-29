# Table.putint

[Русский](table_putint.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L111) · [Implementation](../../limbo/styxnamed_table.b#L190)

```limbo
putint: fn(table: self ref Table, value: int): int;
```

Write an `int` as an exact Number and return the argument on confirmation. This is the operation used for an `int` assigned to a selected member.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

The write may block and reject invalid data or paths. Confirmed conflicts permit retries on a fresh revision. Transport failure after submission can leave the result uncertain. Serialize operations on the shared fid.

```limbo
cell.items[2] = 99;
```
