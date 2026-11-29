# Live records and mixed graphs over typed RPC

[Русский](AGGREGATE.ru.md) · [Native groups](../../../../disVM/runtime/STYX-NATIVE-GROUPS.md) · [vfs.refChannel](../../../../flashVM/doc/STYX_RPC_REF_CHANNEL.md)

The [Limbo publisher](aggregate_pair.b) declares `Model` with `count: int`, `total: big` and an inline `Profile` ADT holding a `ref Details` and `label: string`. The publisher sends the entire instance and three standalone scalar arrays. It replaces `profile.detail` after publication. The next scalar write follows the replacement, while the projected array still holds its initial storage. It also puts a conflicting publication at a later index and checks that the unsuccessful group removes its earlier export.

The [AS2 View program](aggregate_pair.as) receives those groups through the named port. Assigning `row.count` and the array indices changes native Limbo storage. It builds one typed `Packet` Object with a snapshot String and nested `ref row.total` and `ref text[1]` attachments. The Object points back to itself through `loop`. `vfs.refChannel` encodes it and places the bytes into the original typed channel.

The [native Relay module](aggregate_library.b) exposes this signature.

```limbo
turn: fn(input: chan of array of byte): chan of array of byte;
```

`Styxnamed.unpack` reattaches the two exact references. [Styxnamed.project](../../../../disVM/runtime/styx-named-api/project.md) exposes the structured message as a Table. Relay reads the copied title through `view.loop.title`, reads the exact `big` through `view.data[0]`, then writes both live array members. It closes the view and retains the original message to send back. It returns the same mixed graph and a second copied graph. Relay builds the second graph explicitly from two native `Branch` pick variants with a cyclic `next` link. The `project` function documents which variant data are put into the portable Object.

ActionScript checks the alias through `echo.loop.title` and the cycle through `cycle.next.next.label`. Limbo checks the original ADT, array indices, exact decimal values and withdrawal. It prints `PASS native aggregate RPC paired VMs` when all checks succeed.

From an enabled StyxRPC paired build, run `ctest --test-dir <build> -R 'styxrpc-native-aggregate' --output-on-failure`. [Runner and options](mixed_pair.py) cover the interpreter, JIT, Unix sockets and TCP.
