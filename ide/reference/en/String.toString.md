# String.toString

[Русский](../ru/String.toString.md)

Return the text represented by a String value.

## Syntax

```actionscript
text.toString():String
```

## Result and errors

A String object returns its stored text as a primitive, including embedded NUL when present. In the loaded FlashVM profile borrowing the String method for a non-String object returns `undefined`. Use the global `String(value)` conversion for arbitrary values.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `ready`.

```actionscript
var label = "ready";
trace(label.toString());
```

[String.valueOf](String.valueOf.md) · [String](String.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_VALUE.md) · [Implementation](../../../flashVM/src/standard/string.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#toString%28%29)
