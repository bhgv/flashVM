# Live records and mixed graphs over typed RPC

[Русский](AGGREGATE.ru.md) · [Native groups](../../../../disVM/runtime/STYX-NATIVE-GROUPS.md) · [Paired byte channel](../../../../flashVM/doc/STYX_RPC_BYTE_CHANNEL.md)

The [Limbo publisher](aggregate_pair.b) declares `Model` with `count: int`, `total: big` and an inline `Profile` ADT holding a `ref Details` and `label: string`. The publisher sends the entire instance and three standalone scalar arrays. It replaces `profile.detail` after publication. The next scalar write follows the replacement, while the projected array still holds its initial storage. It also puts a conflicting publication at a later index and checks that the unsuccessful group removes its earlier export.

The [AS2 View program](aggregate_pair.as) receives the native groups. Assigning `row.count` and the array indices changes native Limbo storage. It builds a hybrid Table with named and indexed slots. The Table points back to itself through `loop`. Two nested slots carry exact reference descriptors.

The [native Relay module](aggregate_library.b) declares two exports.

```limbo
turn: fn(input: chan of array of byte): chan of array of byte;
transform: fn(input: array of byte): array of byte;
```

`turn` unpacks the mixed channel message, opens a [Table view](../../../../disVM/runtime/styx-named-api/project.md), writes both live slots through the `loop` alias, and returns the same graph and references. The numeric key 2 and the string key "2" retain distinct values.

[The direct call](aggregate_value.as) builds a cyclic Table in AS, packs a copy as the byte-array argument, and unpacks the result. `transform` validates the tags, constructs two native `Branch` pick cases, and increments the count. It creates the reply graph using [Styxnamed.newtable](../../../../disVM/runtime/styx-named-api/newtable.md) and an ordinary back-edge assignment. Writing through that edge in AS updates the returned root while the request keeps its original value.

Finally the publisher sends a live Array of native rows. [The AS reader](aggregate_grid.as) writes through two indices that share one original record. It also checks separate numeric and string keys in each row Table. Limbo checks the underlying row after the AS write, retires all publications, then prints `PASS native aggregate RPC paired VMs`.

From an enabled StyxRPC paired build, run `ctest --test-dir <build> -R 'styxrpc-native-aggregate' --output-on-failure`. [Runner and options](mixed_pair.py) cover the interpreter, JIT, Unix sockets and TCP.
