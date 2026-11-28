# Packet.fromTuple(items)

[Русский](LIMBO-FROM-TUPLE.ru.md) · [Guide](LIMBO-VALUES.md) · [IdentifierValue](view.atg#L178) · [Emission](emit_lim_types.inc)

## Syntax and parameters

```actionscript
Packet.fromTuple(items)
```

`Packet` names a declared ADT and `items` supplies a positional value such as the Array returned by typed RPC. The expression evaluates the input once and reads the declared number of positions starting at zero.

## Result and lifetime

Returns a fresh Object with the declared names. Values are assigned shallowly, with ordinary AS reads of indexes and writes of properties. An absent position yields the usual undefined value. This operation has no remote lifetime or blocking requirement.

## Example

```actionscript
var packet = Packet.fromTuple(proxy.carry(port));
```

[Paired example with the exact Limbo declarations](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)
