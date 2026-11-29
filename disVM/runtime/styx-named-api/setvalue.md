# Cell.setvalue

[Русский](setvalue.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_cell_value.b)

```limbo
Cell.setvalue(value: ref Styxvalue->Value)
```

Encode the borrowed value before writing. The cell replaces its complete value on confirmation and can change type. Invalid value encoding raises before submission. A projected path can fail after sampling the root. A transport error after submission can leave the result uncertain. Inspect the value before retrying a write. Serialize operations on this fid.

A projected lease replaces only the selected member. The client rebuilds portable own data and commits its root with revision checking, retrying confirmed conflicts up to eight attempts. Runtime prototypes, attributes and callbacks are outside the rebuilt data profile. [Cell.at](at.md)

```limbo
cell.setvalue(ref Value.Logical(1));
```
