# Table.puttable

[Русский](table_puttable.ru.md) · [Guide](../STYX-NAMED-TABLE.md) · [Declaration](../../module/styxnamed.m#L180) · [Implementation](../../limbo/styxnamed_table.b#L295)

```limbo
puttable: fn(table: self ref Table, source_table: ref Table): ref Table;
```

Store the value of the borrowed live source view and return its handle. If both views refer to the same cell, resolve the source in the same revision so graph links stay shared. Independent cells use a detached copied subtree.

Requires the loaded Styxnamed module. Use the hosted Limbo compiler for the selector syntax shown here.

The write may block and reject invalid data or paths. Confirmed conflicts permit retries on a fresh revision. Transport failure after submission can leave the result uncertain. Serialize operations on the shared fid.

```limbo
cell.backup = cell.items;
```

An edit in a local [newtable](newtable.md) follows these same copy and alias rules, with no Styx read or revision exchange.
