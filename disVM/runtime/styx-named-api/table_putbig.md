# Table.putbig

[Русский](table_putbig.ru.md) · [Projection](project.md) · [Implementation](../../limbo/styxnamed_table.b)

```limbo
table.putbig(value: big): big
```

Write `value` at the selected live path and return it. The operand covers the full signed 64-bit range. A registry-backed value uses Number within ±9007199254740991 and canonical decimal String outside it. A native `big` export receives signed Int64. Read-only snapshots, rejected types, a stale lease and transfer failure raise an exception. A lost acknowledgement can follow a completed write.

Use a loaded Styxnamed module and a selected Table. Live I/O may block and uses the existing lease. Serialize access to that handle.

```limbo
view.data[0] = big 9223372036854775807;
```
