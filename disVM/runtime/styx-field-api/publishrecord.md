# Styxfield.publishrecord

[Русский](publishrecord.ru.md) · [Native groups](../STYX-NATIVE-GROUPS.md) · [Declaration](../../module/styxfield.m) · [Implementation](../../limbo/styxfield_groups.b)

Capture every direct field of a non-generic, ordinary native ADT. Include `sys.m`, `styxnamed.m` and `styxfield.m`. Load and [initialize Styxfield](init.md) on the paired namespace.

## Syntax

```limbo
publishrecord(prefix: string, writable: int, owner: ref ADT): ref Group
```

| Argument | Meaning |
| --- | --- |
| `prefix` | Absolute paired `.var` path prefix. Prepare its parent directory. Each publication appends a hyphen and a field name or decimal index. |
| `writable` | 0 for read-only or 1 for read/write. |

The hosted compiler supplies the accessors. The owner expression runs once. It must return a non-nil reference to an ADT with 1–64 fields of types `int`, `big` or `string`. Each export uses its original field name. The same ADT variable can later be rebound while the group keeps its original instance.

The returned Group owns its publications. Borrow `group.message` to send the shape and exact references. The call waits for each node reservation and identifies its Qid. A busy path, invalid mode or unavailable publication raises a Limbo exception and withdraws the nodes already created by the call. Serialize publication and [Group.close](group-close.md) with use of the group. Separate fields are separate operations.

```limbo
group := fields->publishrecord("/mounted/demo.dis/.var/state", 1, model);
port.sendvalue(group.message); # Forward the projection while the original group stays open.
```

[Running pair](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
