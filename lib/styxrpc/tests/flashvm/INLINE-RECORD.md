# Publish an array of inline Limbo records

[Русский](INLINE-RECORD.ru.md) · [publishrecord](../../../../disVM/runtime/styx-field-api/publishrecord.md) · [publishrecords](../../../../disVM/runtime/styx-field-api/publishrecords.md)

The [Limbo publisher](inline-record_pair.b) owns an `array of Row`. `Row.label` is a `string` and `Row.metrics` is an `array of Metric`. Each `Metric.amount` has type `big`.

```limbo
Metric: adt { amount: big; };
Row: adt {
    label: string;
    metrics: array of Metric;
};
```

1. The runner creates the paired `.var` directory. Limbo publishes the `Board` containing the rows with access mode 1 and publishes the same row buffer with access mode 0 using `publishrecords`. It evaluates the array argument once.
2. Limbo replaces the first inline record and clears the Board's array field. The published paths still reach the original buffer. `rows[0].label` reads the current record at that index. The published `rows[0].metrics` still holds the array sampled when the group was created.
3. The [AS2 program](inline-record_pair.as) receives both views and changes `board.rows[0].label`. It also writes `"9007199254740993"` to the original nested `amount` slot. The read-only view observes both changes. Limbo verifies that the replacement metrics buffer still holds 44.
4. Limbo closes both groups after the AS2 acknowledgement. It checks that a collision at the nested file withdraws the group's earlier exports. The final single-field example publishes `ref sample(entries)[index()].label`, verifies one evaluation of each operand, updates it through a local Table view and closes the lease.

A nil array becomes an empty Array. Each inline row is a distinct slot even if its fields equal those of another row. The compiler and receiver retain the established named graph and exact reference formats. Rebuild the Limbo publisher and Styxfield together after the update.

```sh
ctest --test-dir <build> -R 'styxrpc-native-inline-record' --output-on-failure
```

Use the [paired test build](../../README.md). The interpreter and JIT run over Unix sockets and TCP. The expected marker is `PASS native inline-record RPC paired VMs`.

[Exact scalar exports](../../../../disVM/runtime/STYX-NATIVE-FIELDS.md) · [Reference arrays](NESTED-RECORD.md)
