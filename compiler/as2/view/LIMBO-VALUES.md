# Limbo values in ActionScript 2 View

[Русский](LIMBO-VALUES.ru.md) · [View compiler](README.md) · [Grammar](view.atg) · [Lowering](emit_lim_types.inc)

Use these source forms with the hosted AS2 View compiler and FlashVM's standard library. View emits ordinary AS values, so they can be read using normal properties and indexes, stored in other objects, and sent through the existing typed RPC APIs. The full AS2 frontend recognizes this syntax. SWF emission for it is in View.

| Expression | Value |
| --- | --- |
| `nil` | ActionScript `null`. Allowed in nullable positions, for example a Limbo string or list. |
| `1::"word"::2` | A fresh Array with three elements. Operands evaluate left to right, cons groups from the right. Nil ends a list, an Array tail extends it, and another tail becomes a final element. |
| `(8, "other word", nil)` | An Array in tuple order. A single parenthesized expression keeps its normal grouping. View supports up to eight tuple positions. |
| `[]`, `[8, "other word", nil]` | Empty or dense Array. View evaluates up to eight explicit elements from left to right. |
| `Packet: adt { sequence: int; text: string; missing: string; };` | Declare a record before the View initializer or handler. The declaration is scoped to that source unit. |
| `Packet(8, "other word", nil)` | A new Object with the declared own fields. The constructor checks the number of expressions; typed RPC checks scalar and collection values at transfer. |
| [`limbo(Packet)`](LIMBO-TYPE.md) | The copied structural shape of the declared ADT, suitable as a channel element. `limbo(ref Packet)` describes the corresponding reference shape for applicable RPC method contracts. |
| [`Packet.channel(slots)`](LIMBO-CHANNEL.md) | A typed local queue with the names of the direct fields. |
| [`Packet.toTuple(record)`](LIMBO-TO-TUPLE.md), [`Packet.fromTuple(items)`](LIMBO-FROM-TUPLE.md) | Project to a positional Array or build a new named Object. Use these conversions with positional endpoints or for explicit projection. |
| `limbo(list of (string, big))` | A String containing the typed wire shape. Also supports `array of`, `chan of`, `int`, `big`, `real`, `byte`, and `string`. |

[Table literals and access](TABLE-LITERAL.md)

## Send a record on a typed channel

```actionscript
Packet: adt {
    sequence: int;
    text: string;
    missing: string;
};

function sendPackets(proxy) {
    var port = Packet.channel(2);                     // The Limbo export expects chan of Packet.
    var first = port.send((8, "other word", nil), Channel.NOWAIT);   // A positional tuple also fits Packet.
    var packet = Packet(17, "native", nil);             // Assign and read its own named fields.
    var second = port.send(packet, Channel.NOWAIT);                 // Copy the three declared fields.
    var result = proxy.carry(port);                    // Read the result by name.
    var closed = port.close();                        // The call has returned the loan.
    return result.text;
}
```

Both sends fit the two-slot queue. DisVM receives two independent ADT values and returns a copy of the first with an incremented sequence. FlashVM uses the held module's verified names for named method arguments, return values, and elements of result channels. The runnable example also sends `[reply, owned]` to a Limbo function expecting `array of Packet`, then reads records through a leased native channel. [Limbo Packet and carry](../../../lib/styxrpc/tests/flashvm/live-stage_library.b#L28) · [Array and result channel declarations](../../../lib/styxrpc/tests/flashvm/packet_values.b#L8) · [Runnable AS2 handler](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)

A method expecting `ref Box` uses an Object constructed as `Box(value)` and the published names for copy-back. Typed channel messages copy ADTs and tuples. See the [live references in named channels](../../../flashVM/doc/STYX_RPC_NAMED_CHANNEL.md) for leases on shared cells.

Declaring an ADT here introduces a structural shape and named constructors. Type names are resolved within the unit. Use a previously declared ADT for a nested field; use an explicit `ref` for a reference shape. These declarations cover data fields in bounded nonrecursive layouts.

[Named ref ADTs](../../../flashVM/doc/STYX_RPC_NAMED_ADT.md) · [Typed channel example](../../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#named-adt-calls)

## Pick cases

```actionscript
Caption: adt {
    id: int;
    pick {
        Text => text: string;
        Count => count: big;
    }
};

var caption = Caption.Text(3, "ready");
var packet = Caption.toTuple(caption); // (3, "ready")
var result = Caption.Text.fromTuple(packet);
var kind = result.tag; // "Text"
var shape = limbo(Caption.Count); // "(ib)"
```

Common fields precede the variant fields in constructor and tuple order.
The Object has an own String `tag` and the declared field names.
`Caption.toTuple(value)` selects the layout from `value.tag`, including when
the argument is a Table received from Limbo. Use `Caption.Text.toTuple(value)`
when the case has already been determined.
`fromTuple` rebuilds that case with its tag. The tuple contains only
declared fields. To call Limbo, give the exported method a fixed tuple
argument or result of that shape. Each case supports up to eight fields
including common fields. `tag` is reserved. The per-unit limit of 32
declarations includes base types and cases. Wire transport of an
arbitrary native pick layout, recursive ADTs, Limbo methods in AS
declarations, and `con`/`iota` remain open.

[AS call](../../../lib/styxrpc/tests/flashvm/named-field_pair.as) ·
[Native ADT and export](../../../lib/styxrpc/tests/flashvm/ref-carrier_library.b) ·
[Live variant projection](../../../lib/styxrpc/tests/flashvm/PICK-RECORD.md)
