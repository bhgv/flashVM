# Limbo values in ActionScript 2 View

[Русский](LIMBO-VALUES.ru.md) · [View compiler](README.md) · [Grammar](view.atg) · [Lowering](emit_lim_types.inc)

Use these source forms with the hosted AS2 View compiler and FlashVM's standard library. View emits ordinary AS values, so they can be read using normal properties and indexes, stored in other objects, and sent through the existing typed RPC APIs. The full AS2 frontend recognizes this syntax. SWF emission for it is in View.

| Expression | Value |
| --- | --- |
| `nil` | ActionScript `null`. Allowed in nullable positions, for example a Limbo string or list. |
| `1::"word"::2` | A fresh Array with three elements. Operands evaluate left to right, cons groups from the right. Nil ends a list, an Array tail extends it, and another tail becomes a final element. |
| `(8, "other word", nil)` | An Array in tuple order. A single parenthesized expression keeps its normal grouping. View supports up to eight tuple positions. |
| `Packet: adt { sequence: int; text: string; missing: string; };` | Declare a record before the View initializer or handler. The declaration is scoped to that source unit. |
| `Packet(8, "other word", nil)` | A new Object with the declared own fields. The constructor checks the number of expressions; typed RPC checks scalar and collection values at transfer. |
| [`limbo(Packet)`](LIMBO-TYPE.md) | The copied structural shape of the declared ADT, suitable as a channel element. `limbo(ref Packet)` describes the corresponding reference shape for applicable RPC method contracts. |
| [`Packet.toTuple(record)`](LIMBO-TO-TUPLE.md), [`Packet.fromTuple(items)`](LIMBO-FROM-TUPLE.md) | Project fields to an Array for by-value transfer, or restore a new Object from the ordered values. |
| `limbo(list of (string, big))` | A String containing the typed wire shape. Also supports `array of`, `chan of`, `int`, `big`, `real`, `byte`, and `string`. |

## Send a record on a typed channel

```actionscript
Packet: adt {
    sequence: int;
    text: string;
    missing: string;
};

function sendPackets(proxy) {
    var port = vfs.localChannel(limbo(Packet), 2);     // The Limbo export expects chan of Packet.
    var first = port.trySend((8, "other word", nil));  // Positional fields of the same value type.
    var packet = Packet(17, "native", nil);            // Keep named fields in ordinary AS code.
    var second = port.trySend(Packet.toTuple(packet));
    var result = Packet.fromTuple(proxy.carry(port)); // Rebuild names from the typed result.
    var closed = port.close();
    return result.text;
}
```

The paired example uses the exact [Limbo Packet declaration and carry prototype](../../../lib/styxrpc/tests/flashvm/live-stage_library.b) and a [runnable AS2 handler](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as). Both sends fit the two-slot queue. The method receives two independent ADT values and returns a value. A method expecting `ref Box` uses an Object constructed as `Box(value)` and the published field names for copy-back. The channel element has by-value semantics. The scoped channel profile currently supports copied ADTs and tuples. Live proxy references inside typed channel elements are outside this profile.

Declaring an ADT here introduces a structural shape and named constructors. Type names are resolved within the unit. Use a previously declared ADT for a nested field; use an explicit `ref` for a reference shape. This initial syntax covers data fields and bounded nonrecursive layouts. There are no Limbo methods, pick variants, con/iota or implicit reference conversions in this AS extension.

[Named ref ADTs](../../../flashVM/doc/STYX_RPC_NAMED_ADT.md) · [Typed channel example](../../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#named-adt-calls)
