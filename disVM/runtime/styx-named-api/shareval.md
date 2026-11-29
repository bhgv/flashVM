# shareval

[Русский](shareval.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m#L259) · [Implementation](../../limbo/styxnamed_cell_val.b#L91)

```limbo
shareval(val: ref Styxvalue->Value): ref Cell
```

Encode the borrowed value and publish a named cell on the default paired session. Return its first owned lease. Invalid data fails before publication. A transport failure raises. Keep the lease while exporting its descriptor and release it with close.

```limbo
cell := named->shareval(ref Value.Numeric(7.5));
```
