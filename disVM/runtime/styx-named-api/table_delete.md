# Styxnamed.Table.delete

[Русский](table_delete.ru.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_table_access.b)

```limbo
delete: fn(table: self ref Table): int;
```

Pass a Table view selecting an own named or numeric member. Use a local Table or a view of a shared Cell. Returns 1 for a removed member and 0 for an absent or protected slot, a whole value, or an attachment in a received projection. Removing an Array index leaves a hole and preserves its logical length.

A local deletion performs no I/O. A shared deletion samples the root, commits at that revision and retries up to eight times on a definite conflict. Serialize access through the same fid. Exhausted retries, an invalid intermediate path and transport failures raise exceptions. After a transport failure with uncertain delivery, inspect the current value before retrying.

```limbo
row.scratch = 1;
removed := row.scratch.delete();
```

[Table.lock](table_lock.md) · [Table.seal](table_seal.md) · [Paired example](../../../lib/styxrpc/tests/flashvm/TABLE-ACCESS.md)
