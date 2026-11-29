# Packet.toTuple(record)

[Русский](LIMBO-TO-TUPLE.ru.md) · [Guide](LIMBO-VALUES.md) · [IdentifierValue](view.atg#L203) · [Emission](emit_lim_types.inc)

## Syntax and parameters

```actionscript
Packet.toTuple(record)
```

`Packet` is a declared ADT in this unit and `record` is a value with the corresponding named fields. The expression evaluates the argument once and reads fields in the declaration's order.

## Result and lifetime

Returns a fresh Array. Each position holds the existing field value. Normal property access can run a getter. The projection is shallow. A later typed call or channel send validates and copies the supported wire values. No direct Styx I/O occurs here.

## Example

```actionscript
var values = Packet.toTuple(packet);
```

[Paired example with the exact Limbo declarations](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)

A qualified case such as `Caption.Text.toTuple(record)` projects common and variant fields by name. The tuple omits the synthetic `tag` field. [Pick](LIMBO-VALUES.md#pick-cases).
