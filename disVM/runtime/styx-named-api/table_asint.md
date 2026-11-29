# Table.asint

[Русский](table_asint.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L103) · [Implementation](../../limbo/styxnamed_table.b#L162)

```limbo
asint: fn(table: self ref Table): int;
```

Read one Number exactly representable as a signed Int32. Fractions, out-of-range values and other kinds raise. A typed `int` assignment or an explicit `int` conversion selects this read.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

Reads may block. Invalid paths, a closed lease or I/O failure raise. Serialize operations on the shared fid.

```limbo
n := int entry;
```
