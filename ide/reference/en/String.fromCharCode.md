# String.fromCharCode

[Русский](../ru/String.fromCharCode.md)

Build a string from a sequence of UTF-16 code units.

## Syntax

```actionscript
String.fromCharCode([...codes]):String
```

## Parameters

- `...codes` — Each numeric input is converted and wrapped to a 16-bit code unit. To encode a supplementary character, supply the high and low surrogate units in order.

## Result and errors

Returns a String containing the supplied units. Loaded SWFs convert numeric arguments according to their AVM1 rules. Conversion or allocation errors can propagate.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `ABC`.

```actionscript
var text = String.fromCharCode(65, 66, 67);
trace(text);
```

[String.charCodeAt](String.charCodeAt.md) · [String.scalarCount](String.scalarCount.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Implementation](../../../flashVM/src/standard/string.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#fromCharCode%28%29)
