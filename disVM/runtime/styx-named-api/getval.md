# Cell.getval

[Русский](getval.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m#L210) · [Implementation](../../limbo/styxnamed_cell_val.b#L75)

```limbo
Cell.getval(): ref Styxvalue->Value
```

Read the cell through its open fid and return the current value as owned typed data. Read can block awaiting the reply. A closed lease, malformed reply, or transport failure raises. Order operations on the same fid sequentially.

A projected lease reads the selected member as owned data. [Cell.at](at.md)

```limbo
current := cell.getval();
```
