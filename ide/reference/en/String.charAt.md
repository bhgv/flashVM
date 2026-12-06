# String.charAt

[Русский](../ru/String.charAt.md)

Copy one UTF-16 unit at the selected zero-based position.

## Syntax

```actionscript
text.charAt([index:Number = 0]):String
```

## Parameters

- `index` — Position in UTF-16 units. Omission selects the first unit in FlashVM.

## Result and errors

Returns the one-unit string or an empty string outside the range. If the position selects one half of a surrogate pair, the result consists of that unit. Use [scalarOffset](String.scalarOffset.md) when you need character boundaries.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `a`.

```actionscript
var text = "cat";
trace(text.charAt(1));
```

[String.charCodeAt](String.charCodeAt.md) · [String.slice](String.slice.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#charAt%28%29)
