# String.toUpperCase

[Русский](../ru/String.toUpperCase.md)

Convert a string to uppercase using the active FlashVM rules.

## Syntax

```actionscript
text.toUpperCase():String
```

## Result and errors

Returns a new String. A loaded SWF uses the Flash case table for individual UTF-16 units. It preserves surrogate units and performs no multi-unit expansion or context-sensitive mapping. An unloaded host uses its own Unicode casing table.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `STRAßE` in a loaded FlashVM movie.

```actionscript
var text = "Straße";
trace(text.toUpperCase());
```

[String.toLowerCase](String.toLowerCase.md) · [String.indexOf](String.indexOf.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_CASE.md) · [Implementation](../../../flashVM/src/standard/string.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#toUpperCase%28%29)
