# Styxfield.publishrecord

[Русский](publishrecord.ru.md) · [Native groups](../STYX-NATIVE-GROUPS.md) · [Declaration](../../module/styxfield.m) · [Implementation](../../limbo/styxfield_groups.b)

Publish nested native ADTs and scalar arrays by their field names and indices. Include `sys.m`, `styxnamed.m` and `styxfield.m`. Load and [initialize Styxfield](init.md) on the paired namespace.

## Syntax

```limbo
publishrecord(prefix: string, writable: int, owner: ref ADT): ref Group
```

| Argument | Meaning |
| --- | --- |
| `prefix` | Absolute paired `.var` path prefix. Prepare its parent directory. Each publication appends a hyphen and a field name or decimal index. |
| `writable` | 0 for read-only or 1 for read/write. |
| `owner` | A non-nil reference to the native ADT, including a root `pick` or an individual case. |

The hosted Limbo compiler supplies the accessors and evaluates the owner expression once. It accepts an acyclic tree of inline or referenced ADTs with `int`, `big`, `string` or arrays of those scalars. Only the root may have a `pick`. The limit is eight named steps per path and 64 declared paths across the supported cases, as well as 64 live scalar leaves counting each array element. Names are taken from the Limbo declarations. Each export appends its dotted path to `prefix`, for example `-settings.limits.0`. The final VFS basename must fit the paired node-name limit.

For a root `pick`, the peer gets a Table with the common fields and the active case's fields. The reserved `tag` key holds the exact case name by value, including when several names share a Limbo layout. Assignments to live scalar fields and array indices follow the selected mode. The `tag` key is constant and rejects both replacement and deletion. AS2 View uses its exact case name for `toTuple`.

A scalar access follows the captured root’s current reference fields, including replacements. If an intermediate reference is nil, the operation fails and can succeed after Limbo repairs the path. Each array is selected once at publication. Its indices remain attached to that storage even if the field is later reassigned. A nil array becomes an empty Array. A nil ancestor of an array or a group exceeding 64 leaves raises an exception and withdraws earlier publications.

The returned Group owns its publications. Borrow `group.message` to send the shape and exact references. The call waits for each node reservation and identifies its Qid. A busy path, invalid mode or unavailable publication raises a Limbo exception and withdraws the nodes already created by the call. Serialize publication and [Group.close](group-close.md) with use of the group. Separate fields are separate operations.

```limbo
group := fields->publishrecord("/mounted/demo.dis/.var/state", 1, model);
port.sendvalue(group.message); # Forward the projection while the original group stays open.
```

[Ordinary record example](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md) · [Variant example](../../../lib/styxrpc/tests/flashvm/PICK-RECORD.md)
