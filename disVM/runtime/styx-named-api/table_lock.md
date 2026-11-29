# Styxnamed.Table.lock

[Русский](table_lock.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_table_access.b)

```limbo
lock: fn(table: self ref Table);
```

Pass a view selecting an existing own key of a local hybrid Table from [Styxnamed.newtable](newtable.md). The operation makes that slot constant even if its current value is nil. To initialize this value in a generic slot, use `putvalue(ref Value.Nullval(0))` with `Value` imported from Styxvalue. A numeric key and the same string spelling are independent. Repeating the call is harmless.

The call returns no value and performs no Styx I/O. It raises on a missing slot, a closed or shared view, or a container with a different kind. The operation leaves the existing graph intact on failure. The snapshot retains the change when transmitted.

```limbo
row := named->newtable();
row.label = "Initial";
row.label.lock();
```

[Table.seal](table_seal.md) · [Table.delete](table_delete.md) · [Paired example](../../../lib/styxrpc/tests/flashvm/TABLE-ACCESS.md)
