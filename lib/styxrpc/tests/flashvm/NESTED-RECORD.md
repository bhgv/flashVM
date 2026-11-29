# Publish nested arrays and tagged references from Limbo

[Русский](NESTED-RECORD.ru.md) · [publishrecord](../../../../disVM/runtime/styx-field-api/publishrecord.md) · [publishrecords](../../../../disVM/runtime/styx-field-api/publishrecords.md)

The [Limbo publisher](nested-record_pair.b) declares a `Board` with a `Layout` field, a `ref Choice` and a nullable tagged reference. In the layout, `rows: array of ref Choice` stores references to variant records. The `Caption` case has `text: string`. The `Count` case has `metrics: array of ref Metric`, and each `Metric.value` is a signed 64-bit `big`.

1. The runner prepares `/mounted/nested-record.dis/.var/`. The publisher initializes Styxfield and Styxnamed and calls `publishrecord` with the address prefix, writable mode `1` and the native Board reference. The compiler generates callbacks from the types. A nested field path yields an exact file, such as `board-layout.rows.2-metrics.0-value`.
2. Limbo replaces the layout array, one saved array entry and the featured tagged reference after constructing the group. The published view still holds the old row references. A local [Table view](../../../../disVM/runtime/styx-named-api/project.md) writes the same Caption through one index and reads the result through its alias. Nil array elements and nil standalone tagged references appear as `null`. A nil array itself has zero length.
3. The [AS2 entry point](nested-record_pair.as) receives the graph from `vfs.chan("/nested-record-rpc")`. The [editor](nested-record_view.as) uses ordinary property access and the exact AS2 View declarations for `Choice` and `Metric`. The Caption's `tag` stays constant. `Choice.toTuple(rows[2])` selects `Count` and places the live metrics Array at position 1, following the common `id`. The script writes a decimal String to the nested `big` without floating-point loss. The Limbo publisher checks the original fields.
4. The publisher closes the group after the acknowledgement, verifies that a nested file was removed, then publishes the same layout in a top-level array of Boards. The reader checks the outer aliases and reports completion. The owner closes the second group and the port.

The fixture checks rollback for a nil intermediate reference, a busy nested export and too many captured positions. For another capture of the same native object, live writes still operate on that object. One captured array shares a Table identity for repeated references. Separate array fields are captured independently.

```sh
ctest --test-dir <build> -R 'styxrpc-native-nested-record' --output-on-failure
```

Use the [paired build options](../../README.md). The four runs use the DisVM interpreter and JIT over Unix sockets and TCP. The success marker is `PASS native nested-record RPC paired VMs`.

[AS2 View toTuple](../../../../compiler/as2/view/LIMBO-TO-TUPLE.md) · [Previous pick example](PICK-RECORD.md)
