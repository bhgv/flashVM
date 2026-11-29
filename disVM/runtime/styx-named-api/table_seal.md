# Styxnamed.Table.seal

[Русский](table_seal.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_table_access.b)

```limbo
seal: fn(table: self ref Table);
```

Protect the selected local hybrid Table from adding, replacing or deleting own slots. Call on the root or on a path whose current value is a Table in the local graph. All aliases to that node observe the protection. Any nested Table or Array follows its own access policy.

The call returns no value and makes no Styx requests. It is idempotent. A shared or closed view, a missing path, or a value of a different kind raises an exception and leaves the graph unchanged. A transmitted snapshot preserves the policy.

```limbo
row := named->newtable();
row.count = 7;
row.seal();
```

[Table.lock](table_lock.md) · [Table.delete](table_delete.md) · [Paired example](../../../lib/styxrpc/tests/flashvm/TABLE-ACCESS.md)
