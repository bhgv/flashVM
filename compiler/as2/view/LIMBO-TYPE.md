# limbo(type)

[Русский](LIMBO-TYPE.ru.md) · [Guide](LIMBO-VALUES.md) · [ShapeLiteral](view.atg#L208) · [Emission](emit_lim_types.inc)

## Syntax and parameters

```actionscript
limbo(type)
```

`type` is a Limbo type expression: primitive, name of a previously declared ADT, `ref` followed by that name, tuple, `array of`, `list of`, or `chan of`. Write the expression directly. It is parsed at compile time. For example `limbo((int, string))` returns `(is)`.

## Result and lifetime

Emits a String of up to 46 shape bytes. An unknown name or out-of-range shape fails compilation. The call performs no VFS access. The chosen transport operation checks the admissible shapes for its profile before transferring values.

## Example

```actionscript
limbo(list of (string, big))
```

[Paired example with the exact Limbo declarations](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)
