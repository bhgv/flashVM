# Packet.fromTuple(items)

[Русский](LIMBO-FROM-TUPLE.ru.md) · [Guide](LIMBO-VALUES.md) · [Grammar](view.atg) · [Emission](emit_lim_types.inc)

## Syntax and parameters

```actionscript
Packet.fromTuple(items)
```

`Packet` names a declared ADT. Evaluate `items` once. For an Array or an indexed object, the expression reads the declared number of positions starting at zero. An Object with all the declared own names can also supply its fields by name.

## Result and lifetime

Returns a fresh Object with the declared names. Values are assigned shallowly through ordinary AS member reads and writes. An absent positional item yields the usual undefined value. The conversion owns no leases and may run the input's ordinary property accessors.

## Example

```actionscript
var packet = Packet.fromTuple((8, "ready", nil));
```

[Paired example with the exact Limbo declarations](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)

A qualified case such as `Caption.Text.fromTuple(items)` builds the selected case and sets its own `tag` to `"Text"`. [Pick](LIMBO-VALUES.md#pick-cases).
