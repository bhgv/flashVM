# Table

[Русский](STYX_RPC_NEW_TABLE.ru.md) · [Implementation](../src/standard/limbo_values.cpp)

```actionscript
new Table()
```

Allocates one independent, empty hybrid Table on the playback owner. It accepts no arguments and returns the new Table. Numeric indices and string fields have separate key domains. The FlashVM context owns the object and collects it with other values. The call does no Styx I/O. Invalid arity or allocation failure raises an error.

The constructor is available in any context with the FlashVM standard library.

```actionscript
var table = new Table();
table[2] = 7;
table["2"] = "name";
table.loop = table;
```

## Use in AS3

Import `flashvm.Table`. Use `is Table` to test a restored table or
`as Table` to keep a typed result. Copying Table through `Async.run`
retains its native methods and ordinary entries in the copied graph.
The same graph can carry independent live `Ref` values.

`table.iterator()` takes no arguments and returns a local cursor
retaining the table and a snapshot of its keys. Each `next()` takes no
arguments, returns `[key, value]` for the next surviving key, and returns
undefined at exhaustion. It reads the value at call time. Later keys
are outside the snapshot. Both methods can be read as bound `Function`
values. Create the cursor in the VM context that owns the table.
[Native iterator](../src/standard/table_methods.cpp) · [Paired worker fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#static-callback-fixture)

[vfs.pack](STYX_RPC_PACK_VAL.md) · [vfs.unpack](STYX_RPC_UNPACK_VAL.md) · [Paired tutorial](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
