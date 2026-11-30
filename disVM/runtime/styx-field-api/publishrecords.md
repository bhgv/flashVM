# Styxfield.publishrecords

[Русский](publishrecords.ru.md) · [Native groups](../STYX-NATIVE-GROUPS.md) · [Declaration](../../module/styxfield.m) · [Implementation](../../limbo/styxfield_groups.b)

```limbo
publishrecords(prefix: string, writable: int, items: array of ref ADT): ref Group
publishrecords(prefix: string, writable: int, items: array of ADT): ref Group
```

Include `sys.m`, `styxnamed.m` and `styxfield.m`. Load and initialize Styxfield on the paired namespace. The hosted Limbo compiler derives accessors for the element type, using the types supported by [publishrecord](publishrecord.md). A `pick` element type can hold different cases in the same array. The tag and active fields are selected separately for each distinct non-nil row.

| Argument | Meaning |
| --- | --- |
| `prefix` | Absolute prefix in an existing paired `.var` directory. For example, index 0 and field `amount` produce `prefix-0-amount`. The complete basename must fit the pairing’s node-name limit. |
| `writable` | 0 for reading or 1 for reading and writing. |
| `items` | Native array of references or inline ADT elements, up to 64 slots. A nil array gives an empty Array. In a reference array, nil becomes null and repeated record references share one Table. Inline rows provide one Table per position. |

Publication evaluates `items` once. For reference arrays it captures the original row references. For inline arrays it captures the buffer and index of each row. Assigning a new inline record to the same index makes its scalar fields visible through the existing Table. Each nested array is anchored separately at publication. Limbo reaches the live fields through [Styxnamed.project](../styx-named-api/project.md). ActionScript uses paths such as `rows[i].records[j].field`.

The Group owns up to 64 live leaves and 64 captured record positions across the outer array and its nested arrays and tagged references, subject to the mounted session’s available files. A busy path, an invalid type or mode, a missing array ancestor, or quotas can refuse the publication. Runtime failures retire all leaves created by this call. Publish and [close the Group](group-close.md) on one owner and keep it alive until the last remote read or write.

```limbo
Row: adt { amount: int; };
entry := ref Row(7);
items := array[] of {entry, entry};
group := fields->publishrecords("/mounted/demo.dis/.var/rows", 1, items);
port.send(ref RecordMessage.Typed(group.message)); # Both row indices share the same original entry.
proof := port.recv();         # The reader confirms its last write.
group.close();
```

[Inline row example](../../../lib/styxrpc/tests/flashvm/INLINE-RECORD.md) · [Arrays of references](../../../lib/styxrpc/tests/flashvm/NESTED-RECORD.md)
