# Copied values and live slots in a named channel

[Русский](STYX_RPC_NAMED_VECTOR.ru.md) · [send](STYX_RPC_NAMED_SEND.md) · [recv](STYX_RPC_NAMED_RECV.md)

A live field can also target a [nested member](STYX_RPC_NAMED_PATH_REFS.md).

Send a dense Array with explicit reference elements through `vfs.chan(path)`
or `os.chan(path)`. Each ordinary element is copied. An element marked
with `ref` uses its own live cell. ActionScript receives an Array with the
same positional layout. Reading a referenced element fetches its current
value. Assigning to that element changes the cell for every lease of the
same identity.

```actionscript
var label = "initial";
var port = vfs.chan("/jobs");
var sent = port.send([17, ref 2, ref label]); // The peer receives two live cells.
```

If the recipient writes to the last element, `label` observes that change.
The first element is a separate copy. Assigning another Array to the name
that holds the received Array replaces the local binding. Cell leases on
reachable elements survive closing the channel.

The matching Limbo declaration is `Styxnamed->Message.Mixed`. The
`items` Array contains `Styxnamed->Field.Data` and
`Styxnamed->Field.Shared` values. The latter exposes a `Cell` with
`getval()`, `setval()` and `close()`. In the example below,
`port` is already open and the sender sends the three elements above.

```limbo
values := load Styxvalue Styxvalue->PATH;
values->init();
pick record := port.recv() {
Typed =>
    pick m := record.message {
    Mixed =>
        pick field := m.items[2] {
        Shared =>
            field.cell.setval(values->text("edited"));
        }
    }
}
```

Use 1 through 64 positions and at most 65,536 bytes per message.
The AS vector form requires all positions to exist and allows direct
cell references, scalars and copied graph snapshots. It rejects additional
named properties, custom accessors and direct module-reference descriptors.
Each copied position has an independent snapshot. Nested graphs retain
their ordinary snapshot semantics. Reading a whole Array published as
one `ref` cell also yields a snapshot.

The [paired AS source](../../lib/styxrpc/tests/flashvm/named_ref_bindings.as)
sends copied values and two cells. [Limbo](../../lib/styxrpc/tests/flashvm/named_pair.b)
changes a string, repeats a numeric cell and returns another cell created
on the Dis side. The program checks shared writes and the original copied
position over Unix and TCP in the interpreter and JIT.

[Wire layout and leases](../../lib/styxrpc/reference/named_channel.md) ·
[AS codec](../src/styxrpc/session_named_vector.cpp) · [Limbo declarations](../../disVM/module/styxnamed.m)
