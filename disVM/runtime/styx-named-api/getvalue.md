# Cell.getvalue

[Русский](getvalue.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_cell_value.b)

```limbo
Cell.getvalue(): ref Styxvalue->Value
```

Read the cell through its open fid and return the current value as owned typed data. Read can block awaiting the reply. A closed lease, malformed reply, or transport failure raises. Order operations on the same fid sequentially.

A projected lease reads the selected member as owned data. [Cell.at](at.md)

```limbo
current := cell.getvalue();
```
