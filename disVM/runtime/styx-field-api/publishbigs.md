# Styxfield.publishbigs

[Русский](publishbigs.ru.md) · [Native groups](../STYX-NATIVE-GROUPS.md) · [Declaration](../../module/styxfield.m) · [Implementation](../../limbo/styxfield_arrays.b)

Publish the original elements of a native Limbo `array of big`. Include `sys.m`, `styxnamed.m` and `styxfield.m`. Load and [initialize Styxfield](init.md) on the paired namespace.

## Syntax

```limbo
publishbigs(prefix: string, writable: int, items: array of big): ref Group
```

| Argument | Meaning |
| --- | --- |
| `prefix` | Absolute paired `.var` path prefix. Prepare its parent directory. Each publication appends a hyphen and a field name or decimal index. |
| `writable` | 0 for read-only or 1 for read/write. |

The group captures the array supplied in `items`. It accepts up to 64 elements. A nil or zero-length array produces an empty portable Array. The projection has one existing index per original element. Rebinding the Limbo variable leaves that storage alive. An assignment to an existing live index changes the native element.

The returned Group owns its publications. Borrow `group.message` to send the shape and exact references. The call waits for each node reservation and identifies its Qid. A busy path, invalid mode or unavailable publication raises a Limbo exception and withdraws the nodes already created by the call. Serialize publication and [Group.close](group-close.md) with use of the group. Separate fields are separate operations.

```limbo
group := fields->publishbigs("/mounted/demo.dis/.var/bigs", 1, array[] of {big 9007199254740993});
port.send(ref RecordMessage.Typed(group.message)); # Forward the projection while the original group stays open.
```

[Running pair](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
