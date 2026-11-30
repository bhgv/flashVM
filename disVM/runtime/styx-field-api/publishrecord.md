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

The hosted Limbo compiler supplies the accessors and evaluates the owner expression once. It accepts an acyclic tree of inline or referenced ADTs with scalar `int`, `big`, and `string` leaves and arrays of those scalars. A field can also hold `array of ADT`, `array of ref ADT` or a `ref` to a tagged record. Rows and tagged references are Tables, with the exact constant `tag` on tagged records. A nil tagged reference appears as `null`.

There are up to eight named steps per row and 32 total selector keys, including array indices. The group admits up to 64 live scalar leaves and 64 captured record positions. An array position counts even if it is nil or an alias. A separately captured tagged reference counts as one position. Names come from the declarations. For example, a field in a nested array uses the suffix `-layout.rows.2-metrics.0-value`. The full basename must fit the paired node-name limit.

For a root `pick`, the peer gets a Table with the common fields and the active case's fields. The reserved `tag` key holds the exact case name by value, including when several names share a Limbo layout. Assignments to live scalar fields and array indices follow the selected mode. The `tag` key is constant and rejects both replacement and deletion. AS2 View uses its exact case name for `toTuple`.

A scalar access follows the captured root’s current ordinary reference fields, including replacements. If an intermediate reference is nil, the operation fails and can succeed after Limbo repairs the path. Publication selects each array, its record references and each separately projected tagged reference once. Reassigning the original field or a record-array entry afterwards leaves the published view attached to its captured storage. A nil array becomes an empty Array. Repeated records within one array share a Table. Nil ancestors of arrays or tagged references and exceeded group limits raise an exception and withdraw earlier publications.

The returned Group owns its publications. Borrow `group.message` to send the shape and exact references. The call waits for each node reservation and identifies its Qid. A busy path, invalid mode or unavailable publication raises a Limbo exception and withdraws the nodes already created by the call. Serialize publication and [Group.close](group-close.md) with use of the group. Separate fields are separate operations.

```limbo
group := fields->publishrecord("/mounted/demo.dis/.var/state", 1, model);
port.send(ref RecordMessage.Typed(group.message)); # Forward the projection while the original group stays open.
```

[Ordinary record example](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md) · [Nested rows and tagged references](../../../lib/styxrpc/tests/flashvm/NESTED-RECORD.md)

An inline array slot follows its current record at the retained index. For example, publishing `board.rows` and then assigning `original[0] = Row(...)` exposes the new row's scalar fields through the same paths. A nested array selected from the previous inline value retains that array's original storage. [Inline arrays](../../../lib/styxrpc/tests/flashvm/INLINE-RECORD.md)
