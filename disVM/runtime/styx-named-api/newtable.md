# Styxnamed.newtable

[Русский](newtable.ru.md) · [Named values](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_projection.b)

```limbo
newtable: fn(): ref Table;
```

Include `sys.m` and `styxnamed.m`. Load and initialize Styxnamed, then import its `Table`. The function accepts no arguments and creates an empty, locally editable hybrid Table. It owns its graph and opens no named service or channel.

Write numeric keys, string keys and nested members with ordinary selectors. A Table from another graph is copied when assigned to a member. An assignment within the same graph adds an identity edge, which can form a cycle. [Table.value](table_value.md) copies the selected subtree for a message. [Table.close](table_close.md) invalidates selectors in the same family. Serialize edits and close on this family. An invalid path or oversized graph raises a Limbo exception before committing that edit.

```limbo
Table, Message: import named;
table := named->newtable();
table[2] = 7;              # Numeric key.
table["2"] = "named";      # Independent string key.
table.next = table;       # One edge back to this Table.
frame := named->pack(ref Message.Data(table.value()));
table.close();
```

[Running typed call](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
