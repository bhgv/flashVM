# String.toLowerCase

[Русский](../ru/String.toLowerCase.md)

Convert a string to lowercase using the active FlashVM rules.

## Syntax

```actionscript
text.toLowerCase():String
```

## Result and errors

Returns a new String. A loaded SWF uses the Flash case table for individual UTF-16 units. It preserves surrogate units and performs no multi-unit expansion or context-sensitive mapping. An unloaded host uses its own Unicode casing table.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `gpu desk` in a loaded FlashVM movie.

```actionscript
var text = "GPU Desk";
trace(text.toLowerCase());
```

[String.toUpperCase](String.toUpperCase.md) · [String.indexOf](String.indexOf.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_CASE.md) · [Implementation](../../../flashVM/src/standard/string.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#toLowerCase%28%29)
