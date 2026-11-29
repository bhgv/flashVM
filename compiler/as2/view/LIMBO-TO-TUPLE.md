# Packet.toTuple(record)

[Русский](LIMBO-TO-TUPLE.ru.md) · [Guide](LIMBO-VALUES.md) · [Compiler](emit_lim_pick.inc) · [FlashVM implementation](../../../flashVM/src/standard/limbo_values.cpp)

## Syntax and parameters

```actionscript
Packet.toTuple(record)
Choice.toTuple(record)
Choice.Caption.toTuple(record)
```

`Packet` or `Choice` names an ADT declared in the AS2 View source unit. `record` is a named Object or Table. The expression evaluates its argument once. For a `pick` base such as `Choice`, it reads the exact String `tag` once to select a declared variant. A live Limbo projection marks this key constant and supplies it through the Table's own data. An explicitly qualified case such as `Choice.Caption` always uses that case's fields.

## Result and lifetime

Returns a fresh Array in declaration order, with common fields first and variant fields next. The tuple excludes the discriminator. Inferred conversion returns `undefined` for a scalar, nil, an absent or non-String tag, or a String that names no declared case. A selected field uses ordinary property access. Reading a live field can block on its owner and propagate a read error. The Array is shallow. A nested Array or Table keeps its identity and any live members, while each scalar slot contains the value read during conversion. A later typed call or channel send validates the tuple against its own signature.

## Example

```actionscript
var values = Packet.toTuple(packet);
var fields = Choice.toTuple(projectedRow); // Chooses from projectedRow.tag.
```

[Paired example and native declarations](../../../lib/styxrpc/tests/flashvm/PICK-RECORD.md) · [Rebuild a known case with fromTuple](LIMBO-FROM-TUPLE.md)
